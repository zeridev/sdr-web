import express from 'express';
import path from 'node:path';
const app = express();
app.set('view engine', 'ejs');
app.set("views", path.join(process.cwd(), 'views'));

app.get('/', (req, res) => {
    res.render('index');
});

// public folder for static files
app.use(express.static(path.join(process.cwd(), 'public')));

app.listen(3000, () => {
    console.log('SDR App listening on port 3000!');
});