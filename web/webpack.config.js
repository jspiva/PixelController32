const path = require('path');
const fs = require('fs');

const directoryPathJS = path.resolve(__dirname, 'src/js');
const indexHtmlPath = path.resolve(__dirname, 'src/index.html');
const faviconPath = path.resolve(__dirname, 'src/favicon.ico');
const webLibCssPath = path.resolve(__dirname, 'lib/css');
const webLibJsPath = path.resolve(__dirname, 'lib/js');
const webLibImgPath = path.resolve(__dirname, 'lib/img');
const webOutputPath = path.resolve(__dirname, 'www');

const entryFiles = fs.readdirSync(directoryPathJS).filter(file => {
    return file.startsWith('pixelcontroller') && file.endsWith('.js');
  });
  
const entry = entryFiles.map(file => path.resolve(directoryPathJS, file));

class CopyWebAssetsPlugin {
    apply(compiler) {
        compiler.hooks.afterEmit.tap('CopyWebAssetsPlugin', () => {
            fs.mkdirSync(webOutputPath, { recursive: true });
            fs.copyFileSync(indexHtmlPath, path.join(webOutputPath, 'index.html'));
            fs.copyFileSync(faviconPath, path.join(webOutputPath, 'favicon.ico'));
            fs.cpSync(webLibCssPath, path.join(webOutputPath, 'css'), { recursive: true, force: true });
            fs.cpSync(webLibJsPath, path.join(webOutputPath, 'js'), { recursive: true, force: true });
            fs.cpSync(webLibImgPath, path.join(webOutputPath, 'img'), { recursive: true, force: true });
        });
    }
}

module.exports ={
    entry: entry,
    output: {
        filename: 'js/pixelcontroller.min.js',
        path: path.resolve(__dirname, 'www')
    },
    plugins: [new CopyWebAssetsPlugin()],
    mode: 'production', // or 'development' depending on your needs
}