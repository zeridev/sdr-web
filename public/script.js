async function generateModemAudio(inputString = "", config) {
    const instance = await createWasm();
    
    // Create an offline context or just use a dummy one for the buffer container
    const tempCtx = new (window.AudioContext || window.webkitAudioContext)({sampleRate: config.sampleRate});
    
    const k = config.sampleRate / config.baudRate;
    const gapSamples = Math.floor(config.characterGap * config.sampleRate);

    // 1. Initialize Wasm
    instance._init_modem(k, config.filterDelay, config.rolloff, config.frequency);

    // 2. Prepare Buffer
    const totalSamples = (inputString.length * 3 * k) + (inputString.length * gapSamples);
    const audioBuffer = tempCtx.createBuffer(1, totalSamples, config.sampleRate);
    const channelData = audioBuffer.getChannelData(0);

    // 3. Process
    const outPtr = instance._malloc(k * 4);
    let offset = 0;

    for (let char of inputString) {
        const code = char.charCodeAt(0);
        const symbols = [(code >> 5) & 0x07, (code >> 2) & 0x07, code & 0x03];

        for (let sym of symbols) {
            instance._get_samples_for_symbol(sym, outPtr);
            // Always grab fresh heap view to prevent 'Index out of Bounds'
            const wasmView = instance.HEAPF32.subarray(outPtr / 4, (outPtr / 4) + k);
            channelData.set(wasmView, offset);
            offset += k;
        }
        offset += gapSamples;
    }

    // 4. Immediate Cleanup (We have the data in JS now, Wasm is no longer needed)
    instance._free(outPtr);
    instance._cleanup();

    return audioBuffer;
}