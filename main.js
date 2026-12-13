const { app, BrowserWindow } = require('electron');
const http = require('http');
const fs = require('fs');
const path = require('path');

const MIME = { '.html': 'text/html', '.js': 'application/javascript', '.css': 'text/css', '.json': 'application/json' };

function startServer(wwwDir) {
  return new Promise((resolve) => {
    const server = http.createServer((req, res) => {
      const clean = (req.url || '/').split('?')[0];
      const filePath = path.join(wwwDir, clean === '/' ? 'index.html' : clean);
      fs.readFile(filePath, (err, data) => {
        if (err) { res.writeHead(404); res.end('Not found'); return; }
        res.writeHead(200, { 'Content-Type': MIME[path.extname(filePath)] || 'application/octet-stream' });
        res.end(data);
      });
    });
    server.listen(0, '127.0.0.1', () => resolve(server.address().port));
  });
}

async function createWindow() {
  const port = await startServer(path.join(__dirname, 'www'));
  const win = new BrowserWindow({
    width: 1280, height: 760, backgroundColor: '#141222', autoHideMenuBar: true,
    webPreferences: { contextIsolation: true, nodeIntegration: false }
  });

  // Fires repeatedly while scanning; give up after 20 s so the button never hangs.
  let bleTimer = null;
  let bleCallback = null;
  win.webContents.on('select-bluetooth-device', (event, list, cb) => {
    event.preventDefault();
    bleCallback = cb;
    const esp = list.find((d) => d.deviceName && d.deviceName.includes('ESP32'));
    if (esp) {
      clearTimeout(bleTimer);
      bleTimer = null;
      cb(esp.deviceId);
    } else if (!bleTimer) {
      bleTimer = setTimeout(() => { bleTimer = null; bleCallback(''); }, 20000);
    }
  });
  win.webContents.session.on('select-serial-port', (event, list, wc, cb) => {
    event.preventDefault();
    // Prefer a real USB device over built-in or Bluetooth COM ports.
    const port = list.find((p) => p.vendorId) || list[0];
    cb(port ? port.portId : '');
  });
  win.webContents.session.setPermissionCheckHandler(() => true);
  win.webContents.session.setDevicePermissionHandler(() => true);
  win.loadURL(`http://127.0.0.1:${port}/index.html`);
}

app.whenReady().then(createWindow);
app.on('window-all-closed', () => { if (process.platform !== 'darwin') app.quit(); });
