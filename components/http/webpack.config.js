const path = require('path');
const fs = require('fs');

//const entry = {};
const directoryPathJS = path.resolve(__dirname, 'src/js'); 

const entryFiles = fs.readdirSync(directoryPathJS).filter(file => {
    return file.startsWith('pixelcontroller') && file.endsWith('.js');
  });
  
const entry = entryFiles.map(file => path.resolve(directoryPathJS, file));


module.exports ={
    entry: entry,
    output: {
        filename: 'pixelcontroller.min.js',
        path: path.resolve(__dirname, 'www/js')
    },
    mode: 'production', // or 'development' depending on your needs
}