#include <Arduino.h>
#include <SPI.h>
#include <WiFi.h>
#include <WebServer.h>
#include "RTClib.h"
#include <SD.h>
#include <TFT_eSPI.h>
#include <RF24.h>
#include <nRF24L01.h>
#include <Wire.h>
#include <LoRa.h>
#include <Esp.h>
#include <TJpg_Decoder.h>
#include <esp_task_wdt.h>
#include <time.h>
#include <EEPROM.h>
#include "esp32-hal-ledc.h"
#include <lua.h>
#include <lualib.h>
#include <lauxlib.h>
#include <driver/i2s.h>
#include <HTTPClient.h>
#include <CRC32.h>
#include <esp_system.h>
#include <ESP32Ping.h>
#include <bitset>
#define IR_SAMPLE_PERIOD_US 17
WebServer server(80);
WebServer OPWD(80);
File uploadFile;
String htmlContent = "";
bool sdAvailable = false;
String normalizePath(String path)
{

  while (path.indexOf("//") >= 0)
  {
    path.replace("//", "/");
  }
  if (path.length() > 1 && path.endsWith("/"))
  {
    path = path.substring(0, path.length() - 1);
  }
  if (!path.startsWith("/"))
  {
    path = "/" + path;
  }
  return path;
}
String getHTML()
{
  String html = "";
  html += "<!DOCTYPE html><html><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<title>SD Card Manager</title><style>";
  html += "*{box-sizing:border-box;margin:0;padding:0;}";
  html += "body{font-family:'Segoe UI',Tahoma,Geneva,Verdana,sans-serif;background:linear-gradient(135deg,#667eea 0%,#764ba2 100%);min-height:100vh;padding:20px;}";
  html += ".container{max-width:1000px;margin:auto;background:white;padding:25px;border-radius:15px;box-shadow:0 20px 60px rgba(0,0,0,0.3);}";
  html += "h1{color:#333;text-align:center;margin-bottom:25px;font-size:2.2em;border-bottom:3px solid #764ba2;padding-bottom:10px;}";
  html += ".path-bar{background:#f8f9fa;padding:15px;border-radius:10px;margin-bottom:20px;border-left:4px solid #764ba2;font-family:monospace;font-size:1.1em;word-break:break-all;}";
  html += ".actions{display:flex;gap:10px;margin-bottom:20px;flex-wrap:wrap;}";
  html += ".btn{padding:10px 20px;border:none;border-radius:8px;cursor:pointer;font-size:14px;font-weight:500;text-decoration:none;display:inline-flex;align-items:center;gap:5px;transition:all 0.3s ease;}";
  html += ".btn-primary{background:#764ba2;color:white;}.btn-primary:hover{background:#5a3d7a;transform:translateY(-2px);}";
  html += ".btn-success{background:#28a745;color:white;}.btn-success:hover{background:#218838;transform:translateY(-2px);}";
  html += ".btn-warning{background:#ffc107;color:#333;}.btn-warning:hover{background:#e0a800;transform:translateY(-2px);}";
  html += ".btn-danger{background:#dc3545;color:white;}.btn-danger:hover{background:#c82333;transform:translateY(-2px);}";
  html += ".btn-secondary{background:#6c757d;color:white;}.btn-secondary:hover{background:#545b62;}";
  html += "table{width:100%;border-collapse:collapse;margin-top:20px;border-radius:10px;overflow:hidden;box-shadow:0 0 20px rgba(0,0,0,0.1);}";
  html += "th{background:#764ba2;color:white;padding:15px;font-weight:500;text-align:left;}";
  html += "td{padding:12px 15px;border-bottom:1px solid #e0e0e0;}";
  html += "tr:hover{background:#f8f9fa;}";
  html += ".folder-row{background-color:#f0f7ff;}.folder-row:hover{background-color:#e3f2fd;}";
  html += ".folder-icon{color:#ffc107;margin-right:10px;}";
  html += ".file-icon{color:#6c757d;margin-right:10px;}";
  html += ".size{color:#6c757d;font-family:monospace;}";
  html += ".actions-cell{display:flex;gap:8px;flex-wrap:wrap;}";
  html += ".modal{display:none;position:fixed;top:0;left:0;width:100%;height:100%;background:rgba(0,0,0,0.5);justify-content:center;align-items:center;z-index:1000;}";
  html += ".modal-content{background:white;padding:30px;border-radius:15px;width:90%;max-width:500px;box-shadow:0 20px 60px rgba(0,0,0,0.3);}";
  html += ".modal-content h3{margin-bottom:20px;color:#333;}";
  html += ".modal-content input[type='text'],.modal-content input[type='file']{width:100%;padding:10px;margin-bottom:20px;border:2px solid #e0e0e0;border-radius:8px;font-size:16px;}";
  html += ".modal-content input[type='text']:focus{border-color:#764ba2;outline:none;}";
  html += ".modal-buttons{display:flex;gap:10px;justify-content:flex-end;}";
  html += ".upload-progress{display:none;margin-top:20px;}";
  html += ".progress-bar{width:100%;height:20px;background:#f0f0f0;border-radius:10px;overflow:hidden;}";
  html += ".progress-fill{height:100%;background:linear-gradient(90deg,#28a745,#20c997);width:0%;transition:width 0.3s ease;}";
  html += ".empty-message{text-align:center;padding:40px;color:#6c757d;font-size:1.2em;background:#f8f9fa;border-radius:10px;margin-top:20px;}";
  html += "@media (max-width:768px){.container{padding:15px;}.actions-cell{flex-direction:column;}.btn{width:100%;justify-content:center;}}";
  html += "</style></head><body>";
  html += "<div class='container'><h1>📁 SD Card Manager</h1>";
  html += "<div class='path-bar' id='currentPath'></div>";
  html += "<div class='actions'>";
  html += "<button class='btn btn-primary' onclick='showUploadModal()'>⬆ Загрузить файл</button>";
  html += "<button class='btn btn-success' onclick='showCreateFolderModal()'>📂 Создать папку</button>";
  html += "<button class='btn btn-secondary' onclick='refreshPage()'>🔄 Обновить</button>";
  html += "</div><div id='fileList'></div></div>";

  html += "<div class='modal' id='uploadModal'><div class='modal-content'>";
  html += "<h3>⬆ Загрузить файл</h3><input type='file' id='fileInput' multiple>";
  html += "<div class='upload-progress' id='uploadProgress'>";
  html += "<div class='progress-bar'><div class='progress-fill' id='progressFill'></div></div>";
  html += "<p style='text-align: center; margin-top: 10px;' id='progressText'>0%</p></div>";
  html += "<div class='modal-buttons'>";
  html += "<button class='btn btn-secondary' onclick='closeModal(\"uploadModal\")'>Отмена</button>";
  html += "<button class='btn btn-primary' onclick='uploadFiles()'>Загрузить</button>";
  html += "</div></div></div>";
  html += "<div class='modal' id='createFolderModal'><div class='modal-content'>";
  html += "<h3>📂 Создать новую папку</h3>";
  html += "<input type='text' id='folderName' placeholder='Имя папки'>";
  html += "<div class='modal-buttons'>";
  html += "<button class='btn btn-secondary' onclick='closeModal(\"createFolderModal\")'>Отмена</button>";
  html += "<button class='btn btn-success' onclick='createFolder()'>Создать</button>";
  html += "</div></div></div>";
  html += "<script>";
  html += "let currentDir='';";
  html += "function refreshPage(){loadFiles(currentDir);}";
  html += "function showUploadModal(){document.getElementById('uploadModal').style.display='flex';document.getElementById('fileInput').value='';document.getElementById('uploadProgress').style.display='none';}";
  html += "function showCreateFolderModal(){document.getElementById('createFolderModal').style.display='flex';document.getElementById('folderName').value='';}";
  html += "function closeModal(m){document.getElementById(m).style.display='none';}";
  html += "function loadFiles(d){currentDir=d;document.getElementById('currentPath').innerHTML='Текущая папка: /'+d;fetch('/list?dir='+encodeURIComponent(d)).then(r=>r.text()).then(h=>document.getElementById('fileList').innerHTML=h);}";
  html += "function uploadFiles(){const f=document.getElementById('fileInput').files;if(f.length===0){alert('Выберите файлы');return;}";
  html += "const p=document.getElementById('uploadProgress');const pf=document.getElementById('progressFill');const pt=document.getElementById('progressText');";
  html += "p.style.display='block';let u=0;";
  html += "for(let i=0;i<f.length;i++){const file=f[i];const fd=new FormData();fd.append('file',file);fd.append('dir',currentDir);";
  html += "fetch('/upload',{method:'POST',body:fd}).then(r=>r.text()).then(r=>{u++;const percent=(u/f.length)*100;pf.style.width=percent+'%';pt.textContent=Math.round(percent)+'%';if(u===f.length){setTimeout(()=>{closeModal('uploadModal');loadFiles(currentDir);},500);}});}}";
  html += "function createFolder(){const n=document.getElementById('folderName').value;if(!n){alert('Введите имя папки');return;}";
  html += "fetch('/createfolder?dir='+encodeURIComponent(currentDir)+'&name='+encodeURIComponent(n)).then(r=>r.text()).then(r=>{closeModal('createFolderModal');loadFiles(currentDir);});}";
  html += "function deleteItem(p,t){if(confirm('Удалить '+t+' '+p+'?')){fetch('/delete?path='+encodeURIComponent(p)).then(r=>{if(r.ok){loadFiles(currentDir);}else{alert('Ошибка удаления');}});}}";
  html += "function downloadFile(p){window.location.href='/download?path='+encodeURIComponent(p);}";
  html += "window.onload=function(){loadFiles('');}";
  html += "</script></body></html>";
  return html;
}
String getFileListHTML(String path)
{
  String html = "";
  String dirPath = path;
  if (dirPath.startsWith("/"))
    dirPath = dirPath.substring(1);
  if (dirPath.length() > 0 && !dirPath.endsWith("/"))
    dirPath += "/";
  Serial.println("Opening directory: /" + dirPath);
  File root = SD.open("/" + dirPath);
  if (!root)
  {
    Serial.println("Failed to open directory");
    return "<div class='empty-message'>❌ Ошибка открытия папки</div>";
  }
  html += "<table><tr><th>Имя</th><th>Размер</th><th>Действия</th></tr>";
  bool hasItems = false;
  File file = root.openNextFile();
  while (file)
  {
    hasItems = true;
    String fullPath = String(file.name());
    String fileName = fullPath;
    int lastSlash = fileName.lastIndexOf('/');
    if (lastSlash >= 0)
    {
      fileName = fileName.substring(lastSlash + 1);
    }
    if (fileName.startsWith("."))
    {
      file = root.openNextFile();
      continue;
    }
    Serial.println("Found: " + fullPath + " (" + (file.isDirectory() ? "DIR" : "FILE") + ")");
    String rowClass = file.isDirectory() ? "folder-row" : "file-row";
    String icon = file.isDirectory() ? "📁" : "📄";
    html += "<tr class='" + rowClass + "'>";
    html += "<td>";
    html += "<span class='";
    if (file.isDirectory())
    {
      html += "folder-icon";
    }
    else
    {
      html += "file-icon";
    }
    html += "'>" + icon + "</span> ";

    if (file.isDirectory())
    {
      html += "<a href='javascript:void(0)' onclick='loadFiles(\"" + dirPath + fileName + "\")'>" + fileName + "</a>";
    }
    else
    {
      html += fileName;
    }
    html += "</td>";
    html += "<td class='size'>";
    if (file.isDirectory())
    {
      html += "-";
    }
    else
    {
      html += String(file.size()) + " байт";
    }
    html += "</td>";
    html += "<td class='actions-cell'>";
    if (file.isDirectory())
    {
      html += "<button class='btn btn-warning' onclick='loadFiles(\"" + dirPath + fileName + "\")'>📂 Открыть</button>";
      html += "<button class='btn btn-danger' onclick='deleteItem(\"" + fullPath + "\", \"папку\")'>🗑 Удалить</button>";
    }
    else
    {
      html += "<button class='btn btn-primary' onclick='downloadFile(\"" + fullPath + "\")'>📥 Скачать</button>";
      html += "<button class='btn btn-danger' onclick='deleteItem(\"" + fullPath + "\", \"файл\")'>🗑 Удалить</button>";
    }
    html += "</td></tr>";
    file = root.openNextFile();
  }
  if (!hasItems)
  {
    html += "<tr><td colspan='3' class='empty-message'>📂 Папка пуста</td></tr>";
  }
  html += "</table>";
  root.close();
  return html;
}
void handleList()
{
  String dir = server.arg("dir");
  Serial.println("List request for: " + dir);
  String html = getFileListHTML(dir);
  server.send(200, "text/html", html);
}
void handleDownload()
{
  if (!server.hasArg("path"))
  {
    server.send(400, "text/plain", "No file specified");
    return;
  }
  String filePath = normalizePath(server.arg("path"));
  Serial.println("Download request for: " + filePath);
  if (!SD.exists(filePath))
  {
    Serial.println("File not found");
    server.send(404, "text/plain", "File not found");
    return;
  }
  File file = SD.open(filePath, FILE_READ);
  if (!file)
  {
    Serial.println("Failed to open file");
    server.send(500, "text/plain", "Failed to open file");
    return;
  }
  String filename = filePath;
  int lastSlash = filename.lastIndexOf('/');
  if (lastSlash >= 0)
  {
    filename = filename.substring(lastSlash + 1);
  }
  Serial.println("Sending file: " + filename + " (" + String(file.size()) + " bytes)");
  server.sendHeader("Content-Disposition", "attachment; filename=\"" + filename + "\"");
  server.streamFile(file, "application/octet-stream");
  file.close();
}
void handleDelete()
{
  if (!server.hasArg("path"))
  {
    server.send(400, "text/plain", "No path specified");
    return;
  }
  String itemPath = normalizePath(server.arg("path"));
  Serial.println("Delete request for: " + itemPath);
  if (!SD.exists(itemPath))
  {
    Serial.println("Item not found");
    server.send(404, "text/plain", "Item not found");
    return;
  }
  File item = SD.open(itemPath);
  if (!item)
  {
    Serial.println("Failed to open item");
    server.send(500, "text/plain", "Failed to open item");
    return;
  }
  bool deleted = false;
  if (item.isDirectory())
  {
    item.close();
    Serial.println("Attempting to remove directory");
    deleted = SD.rmdir(itemPath);
    if (!deleted)
    {
      Serial.println("Directory not empty or can't remove");
    }
  }
  else
  {
    item.close();
    Serial.println("Attempting to remove file");
    deleted = SD.remove(itemPath);
  }

  if (deleted)
  {
    Serial.println("Delete successful");
    server.send(200, "text/plain", "OK");
  }
  else
  {
    Serial.println("Delete failed");
    server.send(500, "text/plain", "Delete failed");
  }
}
void handleCreateFolder()
{
  if (!server.hasArg("dir") || !server.hasArg("name"))
  {
    server.send(400, "text/plain", "Missing parameters");
    return;
  }
  String dir = server.arg("dir");
  String name = server.arg("name");
  String fullPath = normalizePath("/" + dir + "/" + name);
  Serial.println("Creating folder: " + fullPath);
  if (SD.mkdir(fullPath))
  {
    Serial.println("Folder created successfully");
    server.send(200, "text/plain", "OK");
  }
  else
  {
    Serial.println("Failed to create folder");
    server.send(500, "text/plain", "Failed to create folder");
  }
}
void handleUpload()
{
  if (server.uri() != "/upload")
    return;
  HTTPUpload &upload = server.upload();
  if (upload.status == UPLOAD_FILE_START)
  {
    String dir = server.arg("dir");
    String filename = upload.filename;
    String fullPath = normalizePath("/" + dir + "/" + filename);
    Serial.println("Uploading file to: " + fullPath);
    uploadFile = SD.open(fullPath, FILE_WRITE);
    if (!uploadFile)
    {
      Serial.println("Failed to create file");
    }
  }
  else if (upload.status == UPLOAD_FILE_WRITE)
  {
    if (uploadFile)
    {
      uploadFile.write(upload.buf, upload.currentSize);
    }
  }
  else if (upload.status == UPLOAD_FILE_END)
  {
    if (uploadFile)
    {
      uploadFile.close();
      Serial.println("Upload complete. Size: " + String(upload.totalSize));
      server.send(200, "text/plain", "OK");
    }
    else
    {
      server.send(500, "text/plain", "Failed to save file");
    }
  }
}
void handleRoot()
{
  server.send(200, "text/html", getHTML());
}
String ssid = "";
String password = "";
void joystick();
void drawString(int16_t x, int16_t y, const String &str, uint16_t color, uint16_t bgColor = TFT_BLACK);
void drawIcon(int16_t x, int16_t y, char c, uint16_t color, uint16_t bgColor = TFT_BLACK);
void date_and_time();
void opros();
void Functions();
void mainmenu();
void drawBoards(int colorA = 0xFFFFFF, int colorB = 0x000000);
void drawSelector();
class WavePlayer;
void Settings();
void K_File();
void moveFile();
void radio433func();
void IRfunc();
void TimerAndStopwatchMenu();
void Wififunc();
void applyWiFiMode();
void nrf24l01func();
void ZeroFlags();
void drawJpeg(const char *filename, int xpos, int ypos);
void anim();
void exitFunc();
void clearArrLen();
void Diagnostics();
void diagnostic_process(uint8_t preset);
int Dialog_message(const String title, const String message, int num_of_selections, const String sel1 = "", const String sel2 = "", const String sel3 = "");
void drawTextInDialog(String text);
String formatTime(int hours, int minutes);
void setTimeDate();
void processSetTD();
String formatTimeWithSeconds(int hours, int minutes, int seconds);
bool tft_output(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t *bitmap);
void setBatterySettings();
void update_RTC(int hourIndex, int minuteIndex, int second, int day, int month, int year);
void statusBar();
void setSystemTime(int year, int month, int day, int hour, int minute, int second);
String selectFileWithExtension(String extension, String title = "Select file");
String selectFileSimple(String extension, String prompt = "Select file");
String keyboard(String hintText, String srcText = "");
float mapFloat(float x, float in_min, float in_max, float out_min, float out_max);
String getIRFilename();
bool copyFile(const String srcPath, const String dstPath);
String readLine(File &file);
void buildLineIndex(File file);
int utf8len(const String &str);
void transmitIRFile(String path);
void ESPAV(String path);
void credsParser(String RAWstr);
RTC_DS1307 rtc;
const uint8_t nrf24l01NCS = 15;
const uint8_t nrf24l01CE = 25;
const uint8_t IKtransmitter = 16;
const uint8_t IKreciever = 39;
const uint8_t pinjoystick = 36;
const uint8_t SDcs = 5;
const uint8_t RTCscl = 22;
const uint8_t RTCSDA = 21;
const uint8_t speaker = 26;
const uint8_t voltage_meter = 34;
const uint8_t LoRacs = 27;
const uint8_t LoRaDIO0 = 32;
SPIClass sd_spi = SPIClass(VSPI);
SPIClass nrf24l01_spi = SPIClass(HSPI);
SPIClass tft_spi = SPIClass(VSPI);
SPIClass LoRa_spi = SPIClass(VSPI);
TFT_eSPI tft = TFT_eSPI();
RF24 radio(nrf24l01CE, nrf24l01NCS);
const String channels[] = {"EACH", "EVERY_SECOND", "EVERY_THIRD", "EVERY_TENTH"};
const rf24_datarate_e nrfSpeeds[] = {RF24_250KBPS, RF24_1MBPS, RF24_2MBPS};
const String nrfSpeedsStr[] = {"RF24_250KBPS", "RF24_1MBPS", "RF24_2MBPS"};
const String daysOfTheWeek[7] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
String hourStrings[]{"00", "01", "02", "03", "04", "05", "06", "07", "08", "09", "10", "11", "12", "13", "14", "15", "16", "17", "18", "19", "20", "21", "22", "23"};
String minuteStrings[]{"00", "01", "02", "03", "04", "05", "06", "07", "08", "09", "10", "11", "12", "13", "14", "15", "16", "17", "18", "19", "20", "21", "22", "23", "24", "25", "26", "27", "28", "29", "30", "31", "32", "33", "34", "35", "36", "37", "38", "39", "40", "41", "42", "43", "44", "45", "46", "47", "48", "49", "50", "51", "52", "53", "54", "55", "56", "57", "58", "59"};
const uint16_t icons[][16] = {
    {0x0000, 0xFFF8, 0x9FFC, 0x9FFC, 0x9FFC, 0xDFE4, 0x7FCC, 0x3FCC, 0x1FCC, 0x1FCC, 0x1FE4, 0x1FFC, 0x1FFC, 0x1FFC, 0x0FF8, 0x0000}, // folder
    {0x0000, 0x0000, 0x7FFE, 0x77F2, 0x6FFA, 0x5FFE, 0x7FFE, 0x7FFE, 0x7FFE, 0x7FFE, 0x57FE, 0x2FFE, 0x17FE, 0x0FFE, 0x0000, 0x0000}  // file
};
const String symb[5][10]{{"1", "2", "3", "4", "5", "6", "7", "8", "9", "0"}, {"q", "w", "e", "r", "t", "y", "u", "i", "o", "p"}, {"a", "s", "d", "f", "g", "h", "j", "k", "l", "^"}, {"z", "x", "c", "v", "b", "n", "m", ";", ":", "<-"}, {"#!", ",", "-", ".", "SP", "_", "+", "*", "/", "←"}};
const String shiftSymb[5][10]{{"1", "2", "3", "4", "5", "6", "7", "8", "9", "0"}, {"Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P"}, {"A", "S", "D", "F", "G", "H", "J", "K", "L", "^"}, {"Z", "X", "C", "V", "B", "N", "M", ";", ":", "<-"}, {"#!", ",", "-", ".", "SP", "_", "+", "*", "/", "←"}};
const String spec_symb[5][10]{{"1", "2", "3", "4", "5", "6", "7", "8", "9", "0"}, {"/", "<", ">", "'", "{", "}", "[", "]", "=", "0"}, {"&", "#", "$", "%", "_", "-", "+", "(", ")", "|"}, {"@", "*", "^", "№", ":", ";", "!", "?", "~", "`"}, {"ABC", "", "", "", "SP", "SP", "", "", "", "←"}};
const String months[12]{"jan", "feb", "mar", "apr", "may", "jun", "jul", "aug", "sep", "oct", "nov", "dec"};
const uint16_t WHITE = TFT_WHITE;
const uint16_t BLACK = TFT_BLACK;
const uint16_t RED = TFT_RED;
const uint16_t YELLOW = TFT_YELLOW;
const uint16_t GREEN = TFT_GREEN;
const uint16_t BLUE = TFT_BLUE;
const uint16_t ORANGE = TFT_ORANGE;
const uint16_t AQUA = TFT_CYAN;
const uint16_t PURPLE = TFT_PURPLE;
const uint16_t MAGENTA = TFT_MAGENTA;
const uint16_t LIGHT_GRAY = TFT_LIGHTGREY;
const uint16_t MIDDLE_GRAY = 0x8410;
const uint16_t DARK_GRAY = 0x4208;
const uint16_t BACKGROUND_COLOR = 0x7BCF;
const size_t BUF_FRAMES = 1024;
uint8_t raw[BUF_FRAMES * 4];
int16_t out[BUF_FRAMES];
const int EEPROM_SIZE = 512;
uint8_t nrfselectedspeed = 0;
uint8_t selectedchannels = 0;
bool firstRunsTD = true;
bool firstRunpsTD = true;
uint8_t pressnow;
String ttime = "";
String date = "";
DateTime now;
String typecard;
uint8_t isPlaying = 0;
String soundName = "";
int listnow;
int listBefore;
int flag2 = 0;
uint32_t lastpress;
uint8_t activebutton = 0;
bool flagpress;
bool flag3;
bool flag4;
bool flag5;
bool flag6;
bool flag7;
bool flag8;
bool flag9;
bool flag17, flag18, flag19;
uint8_t SDcardType, SDcardSize;
uint8_t pagenow, pagebefore;
int selectorfunc;
String activedir = "";
bool exitflag;
uint32_t lastpresstimer1;
String lastfilename = "";
bool flag10;
bool flag1 = 0;
String beforetime = "";
uint8_t attackSTOP = 0;
uint8_t animflag = 0;
uint32_t anim_delay = 0;
String garbageStringForAttack = "";
bool flag11, flag12, flag13, flag14, flag15, flag16, flag20, flag27, flag28, flag29, flag30, flag31, flag32, flag33, flag34, flag35 = 0;
uint8_t statusbarflag = 0;
uint8_t lengthOfString[10];
uint8_t diag_preset = 0;
const int batteryPin = 34;
float voltageRead = 0.0;
float batteryVoltage = 0.0;
String strbatteryVoltage = "";
int xStep = 0;
int yStep = 0;
int xFlag = 0;
int yFlag = 0;
uint8_t yCurrent = 11;
uint8_t xCurrent = 11 + (6 * lengthOfString[0]);
uint16_t repairColor = 0x0000;
String currentHour = "";
String currentMinute = "";
uint8_t indexHour = 0;
uint8_t indexMinute = 0;
uint8_t selected_item = 0;
uint8_t listnow_before = 0;
uint32_t timer1 = 0;
bool flag21 = 0, flag22 = 0, flag23 = 0, flag24 = 0, flag25 = 0, flag26 = 0;
bool diag_flag1, diag_flag2, diag_flag3, diag_flag4 = 0;
bool pass = false;
bool flagstartpos = 0;
int R1 = 10000;
int R2 = 20000;
double k = 1.6005;
String sourcePath;
String targetPath = "/";
uint8_t move_step = 0;
uint8_t target_listnow = 0;
uint8_t target_page = 0;
std::vector<String> target_Objects;
std::vector<char> target_Object_types;
int target_numObjects = 0;
bool isFileSelected = false;
String textInStatusBar = "";
int64_t StatusBarTimer = -5001;
std::vector<String> Objects = {};
int currentPage = 0;
String currentPath = "/";
bool explorer = 1;
int lastPage = 0;
String selectedFilePath = "";
bool fileSelectionDone = false;
bool keyboardActive = 0;
byte DEUI = 0;
byte wifimode = 0;
uint16_t textanimcount = 0;
uint32_t textdelay = 0;
File textFile;
bool exitrequest = 0;
bool WAVPLAYNOW = false;
int totalTimeAudio = 0;
int currentTimeAudio = 0;
int framesprogress = 0;
int publicSampleRate = 0;
bool restartWAVrequest = 0;
bool pauserequest = 0;
bool ESPAV_justEntered = true;
int Xcurrentposition = 0;
int Xbeforeposition = 0;
int Ycurrentposition = 0;
int Ybeforeposition = 0;
bool needToRedrawAllLines = 0;
bool needToRedrawOneLine = 0;
int needToRedrawtwoLines[2];
int currentVidimstr = 0;
int beginNumStr = 0;
int endNumStr = 0;
int filestrposition = 0;
std::vector<int> BeginsOfStr;
int actionmenupos = 0;
uint8_t IRBUFFER[512];
uint64_t lastMicros = 0;
String textILO_srcpath = "";
String WIFICRED = "";
bool sortMenuActive = false;
int  sortMenuPos    = 0;
unsigned long sortMenuTimer = 0;
std::vector<char> Object_types = {};
bool sortMenuCooldown = false;
bool timerSetFlag = 0;
bool needToRedrawTimer = 0;
uint64_t totalSecondsTimer = 0;
enum SortMode {
  SORT_NAME_ASC = 0,
  SORT_NAME_DESC,
  SORT_EXT_ASC,
  SORT_EXT_DESC
};
  const size_t BUFFER_SIZE = 512;
  uint8_t buffer1[BUFFER_SIZE];
// карта настроек по адресам: DEUI 0 (1 байт), wifimode 1 (1 байт)...
class WavePlayer
{
private:
  int pwmPin;
  uint16_t volumeInt = 128;
  bool i2sInitialized = false;

public:
  WavePlayer(int pin, int channel = 0)
      : pwmPin(pin)
  {
    (void)channel;
  }


void begin()
{
  if (i2sInitialized) return;
  i2s_config_t i2s_config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX | I2S_MODE_DAC_BUILT_IN),
    .sample_rate = 8000,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_MSB,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 8,
    .dma_buf_len = 256,
    .use_apll = false,
    .tx_desc_auto_clear = true,
    .fixed_mclk = 0
  };
  esp_err_t err = i2s_driver_install(I2S_NUM_0, &i2s_config, 0, NULL);
  if (err != ESP_OK) {
    return;
  }
  i2sInitialized = true;
  i2s_set_pin(I2S_NUM_0, NULL);
  i2s_set_dac_mode(I2S_DAC_CHANNEL_LEFT_EN);
  i2s_zero_dma_buffer(I2S_NUM_0);
}

void detach()
{
  if (!i2sInitialized) return;
  i2s_zero_dma_buffer(I2S_NUM_0);
  i2s_stop(I2S_NUM_0);
  i2s_set_dac_mode(I2S_DAC_CHANNEL_DISABLE);
  i2s_driver_uninstall(I2S_NUM_0);
  i2sInitialized = false;
}


  void setVolume(float v)
  {
    if (v < 0.0f) v = 0.0f;
    if (v > 1.0f) v = 1.0f;
    volumeInt = (uint16_t)(v * 256);
  }
  int getVolumePercent() {
    return (int)(((float)volumeInt / (float)256) * 100);
  }
  bool playWAV(const char *filename)
  {
    File file = SD.open(filename, FILE_READ);
    if (!file) {return false; WAVPLAYNOW = false;}
    uint8_t hdr[12];
    if (file.read(hdr, 12) != 12 || memcmp(hdr, "RIFF", 4) != 0 || memcmp(hdr + 8, "WAVE", 4) != 0)
    {
      file.close();
      WAVPLAYNOW = false;
      return false;
    }
    uint16_t numChannels = 1;
    uint32_t sampleRate = 8000;
    uint16_t bitsPerSample = 8;
    uint32_t dataStartPos = 0;
    uint32_t dataSize = 0;
    bool haveFmt = false, haveData = false;
    while (file.available() >= 8)
    {
      uint8_t chunkId[4], sizeBytes[4];
      file.read(chunkId, 4);
      file.read(sizeBytes, 4);
      uint32_t chunkSize = sizeBytes[0] | (sizeBytes[1] << 8) | (sizeBytes[2] << 16) | ((uint32_t)sizeBytes[3] << 24);

      if (memcmp(chunkId, "fmt ", 4) == 0)
      {
        uint8_t fmt[16];
        uint32_t toRead = min(chunkSize, (uint32_t)16);
        file.read(fmt, toRead);
        if (chunkSize > toRead) file.seek(file.position() + (chunkSize - toRead));
        numChannels   = fmt[2] | (fmt[3] << 8);
        sampleRate    = fmt[4] | (fmt[5] << 8) | (fmt[6] << 16) | ((uint32_t)fmt[7] << 24);
        bitsPerSample = fmt[14] | (fmt[15] << 8);
        haveFmt = true;
      }
      else if (memcmp(chunkId, "data", 4) == 0)
      {
        dataSize = chunkSize;
        haveData = true;
        dataStartPos = file.position();
        break;
      }
      else
      {
        if (chunkSize & 1) chunkSize++;
        file.seek(file.position() + chunkSize);
      }
    }
    publicSampleRate = sampleRate;
    if (!haveFmt || !haveData || (bitsPerSample != 8 && bitsPerSample != 16))
    {
      file.close();
      WAVPLAYNOW = false;
      return false;
    }

    i2s_set_clk(I2S_NUM_0, sampleRate, I2S_BITS_PER_SAMPLE_16BIT, I2S_CHANNEL_MONO);

    uint32_t bytesPerSample = (bitsPerSample / 8) * numChannels;
    uint32_t totalFrames = dataSize / bytesPerSample;
    totalTimeAudio = (uint32_t)((uint64_t)totalFrames * 1000UL / sampleRate);



    uint32_t framesLeft = totalFrames;
    uint32_t frameCounter = 0;
    while (framesLeft > 0)
    {
      framesprogress = map(frameCounter, 0, totalFrames, 0, 100);
      currentTimeAudio = (uint32_t)((uint64_t)frameCounter * 1000UL / sampleRate);
      size_t framesToRead = min((uint32_t)BUF_FRAMES, framesLeft);
      size_t bytesRead = file.read(raw, framesToRead * bytesPerSample);
      size_t framesRead = bytesRead / bytesPerSample;
      if (framesRead == 0) break;

      for (size_t i = 0; i < framesRead; i++)
      {
        uint8_t *frame = raw + i * bytesPerSample;
        uint8_t sample8;

        if (numChannels == 1)
        {
          sample8 = (bitsPerSample == 8) ? frame[0]
                     : (uint8_t)(((int16_t)(frame[0] | (frame[1] << 8)) >> 8) + 128);
        }
        else
        {
          int32_t sum = 0;
          for (int ch = 0; ch < numChannels; ch++)
          {
            if (bitsPerSample == 8) sum += frame[ch];
            else
            {
              int16_t s16 = frame[ch * 2] | (frame[ch * 2 + 1] << 8);
              sum += (s16 >> 8) + 128;
            }
          }
          sample8 = (uint8_t)(sum / numChannels);
        }

        int16_t centered = (int16_t)sample8 - 128;
        centered = (centered * volumeInt) >> 8;
        sample8 = (uint8_t)(centered + 128);
        out[i] = ((int16_t)sample8) << 8;
      }

      size_t bytesWritten = 0;
      i2s_write(I2S_NUM_0, out, framesRead * sizeof(int16_t), &bytesWritten, portMAX_DELAY);

      frameCounter += framesRead;
      if ((frameCounter & 0x3FF) == 0)
      {
        esp_task_wdt_reset();
        ESPAV(filename);
        if (exitrequest)
        {
          i2s_zero_dma_buffer(I2S_NUM_0);
          file.close();
          WAVPLAYNOW = false;
          exitFunc();
          return true;
        }
        if (restartWAVrequest) {
          restartWAVrequest = 0;
          file.seek(dataStartPos);
          framesLeft = totalFrames;
          frameCounter = 0;
          i2s_zero_dma_buffer(I2S_NUM_0);
          flag5 = 0;
        }
        while (pauserequest) {
          ESPAV(filename);
        }
      }
      framesLeft -= framesRead;
    }
    i2s_zero_dma_buffer(I2S_NUM_0);
    file.close();
    WAVPLAYNOW = false;
    exitrequest = 1;
    ESPAV_justEntered = true;
    return true;
  }
};
WavePlayer sound(26, 0);
void ESPAV(String path) {
  joystick();
  if (ESPAV_justEntered) {
    if (pressnow == 0) {
      ESPAV_justEntered = false;
    }
  }

  static String filename;
  static uint32_t animTimer;
  static int currentanimX = 4;
  static String duration = "";
  static String position = "";
  static int maxnegativeX;
  static bool needToRedrawFilename;
  static int activeElement = 2;
  static uint32_t lastmillis = 0;
  static bool playState = false;
  static float volume = 0;
  static int verticalSelector = 1;

  if (volume < 0) {
    volume = 0;
  }

  if (volume > 100) {
    volume = 100;
  }

  if (!WAVPLAYNOW) {
    WAVPLAYNOW = true;
    playState = true;
    sound.begin();
    sound.playWAV(path.c_str());
  }

  duration = String(totalTimeAudio / 60000UL) + ":" + (((totalTimeAudio / 1000UL) % 60) < 10 ? "0" : "") + String((totalTimeAudio / 1000UL) % 60);
  position = String(currentTimeAudio / 60000UL) + ":" + (((currentTimeAudio / 1000UL) % 60) < 10 ? "0" : "") + String((currentTimeAudio / 1000UL) % 60);

  if (!flag3) {
    File file = SD.open(path);
    filename = file.name();
    maxnegativeX = -(tft.textWidth(filename));
    file.close();
    flag3 = !flag3;
    animTimer = millis();
    volume = sound.getVolumePercent();
  }

  if (millis() - animTimer > 40) {
    animTimer = millis();
    needToRedrawFilename = 1;
    currentanimX -= 1;
  }

  if (needToRedrawFilename) {
    if (currentanimX > maxnegativeX) {
      tft.fillRect(2, 6, 128, 7, TFT_WHITE);
      tft.drawString(filename, currentanimX, 6);
      tft.fillRect(0, 6, 2, 8, 0x57ef);
      tft.fillRect(157, 6, 3, 8, 0x57ef);
      needToRedrawFilename = false;
    }
    else if (currentanimX == maxnegativeX) {
      tft.fillRect(0, 6, 2, 7, 0x57ef);
      tft.fillRect(157, 6, 3, 8, 0x57ef);
      currentanimX = 164;
      needToRedrawFilename = false;
    }
  }

  if (!flag1) {
    repairColor = 0x57ef;
    tft.fillRectVGradient(0, 0, TFT_HEIGHT, 20, TFT_BLACK, 0x57ef);
    tft.fillRect(0, 20, TFT_HEIGHT, 60, 0x57ef);
    tft.fillRectVGradient(0, 60, TFT_HEIGHT, TFT_WIDTH - 60, 0x57ef, TFT_BLACK);
    drawJpeg("/ESP_EPTD/EPTD_ICONS/ESPAV/ESPAV_logo.jpg", 115, 17);
    flag1 = !flag1;
  }
  if (!flag2) {
    tft.fillRoundRect(15, 60, TFT_HEIGHT - 30, 30, 7, TFT_WHITE);
    tft.drawRect(17, 75, TFT_HEIGHT - 34, 4, TFT_BLACK);
    tft.fillRoundRect(2, 4, 156, 11, 5, TFT_WHITE);
    tft.fillRoundRect(15, 94, 25, 20, 5, (activeElement == 1) ? TFT_GREEN : TFT_WHITE);
    tft.fillRoundRect(70, 94, 25, 20, 5, (activeElement == 2) ? TFT_GREEN : TFT_WHITE);
    tft.fillRoundRect(120, 94, 25, 20, 5, (activeElement == 3) ? TFT_GREEN : TFT_WHITE);
    flag2 = !flag2;
  }
  if (!flag7) {
    tft.fillRoundRect(15, 20, 98, 25, 8, TFT_WHITE);
    if ((int)volume > 0 && (int)volume < 35) {
      drawJpeg("/ESP_EPTD/EPTD_ICONS/ESPAV/low_sound_white.jpg", 17, 23);
    } else if ((int)volume > 35 && (int)volume < 60) {
      drawJpeg("/ESP_EPTD/EPTD_ICONS/ESPAV/med_sound_white.jpg", 17, 23);
    } else if ((int)volume > 60) {
      drawJpeg("/ESP_EPTD/EPTD_ICONS/ESPAV/high_sound_white.jpg", 17, 23);
    } else if ((int)volume == 0) {
      drawJpeg("/ESP_EPTD/EPTD_ICONS/ESPAV/no_sound_white.jpg", 17, 23);
    }
    tft.fillRect(47, 32, 48, 2, TFT_WHITE);
    tft.fillRect(47, 32, map(volume, 0, 100, 0, 48), 2, TFT_BLACK);
    tft.fillCircle(47 + map(volume, 0, 100, 0, 48), 32, 2, TFT_BLACK);
    tft.drawRoundRect(43, 27, 50, 11, 5, TFT_BLACK);
    drawString(95, 29, String(sound.getVolumePercent()) + "%", TFT_BLACK, TFT_WHITE);
    flag7 = !flag7;
  }
  if (!flag6) {
    flag6 = !flag6;
    if (activeElement == 1) {
      drawJpeg("/ESP_EPTD/EPTD_ICONS/ESPAV/back_green.jpg", 16, 95);
    }
    else {
      drawJpeg("/ESP_EPTD/EPTD_ICONS/ESPAV/back_white.jpg", 16, 95);
    }
    if (activeElement == 2) {
      if(playState == 0) {
      drawJpeg("/ESP_EPTD/EPTD_ICONS/ESPAV/play_green.jpg", 71, 95);
    } else {
      drawJpeg("/ESP_EPTD/EPTD_ICONS/ESPAV/pause_green.jpg", 71, 95);
    }
  } else {
    if(playState == 0) {
      drawJpeg("/ESP_EPTD/EPTD_ICONS/ESPAV/play_white.jpg", 71, 95);
    } else {
      drawJpeg("/ESP_EPTD/EPTD_ICONS/ESPAV/pause_white.jpg", 71, 95);
    }
  }
  if (activeElement == 3) {
    drawJpeg("/ESP_EPTD/EPTD_ICONS/ESPAV/exit_green.jpg", 121, 95);
  } else {
    drawJpeg("/ESP_EPTD/EPTD_ICONS/ESPAV/exit_white.jpg", 121, 95);
  }
  }
  if (!flag5) {
    tft.fillRect(18, 76, map(framesprogress, 0, 100, 0, TFT_HEIGHT - 35), 2, TFT_BLACK);
    drawString(17, 81, position, TFT_BLACK, TFT_WHITE);
    drawString(118, 81, duration, TFT_BLACK, TFT_WHITE);
    drawString(20, 62, "SampleRate: " + String(publicSampleRate), TFT_BLACK, TFT_WHITE);
    if (publicSampleRate != 44100) {
      drawString(90, 62, "value deviation", TFT_RED, TFT_WHITE);
    }
    flag5 = !flag5;
  }
  if (millis() - lastmillis >= 1000) {
    lastmillis = millis();
    flag5 = false;
  }
  if (!ESPAV_justEntered && millis() - lastpresstimer1 > 400) {
    lastpresstimer1 = millis();
    if (pressnow == 1) {
      if (verticalSelector == 1) {
        verticalSelector = 0;
      }
    }
    if (pressnow == 5) {
      if (verticalSelector == 0) {
        verticalSelector = 1;
      }
    }
    if (pressnow == 2) {
      if (verticalSelector == 0) {
        volume--;
        sound.setVolume(0.01 * (float)volume);
        flag7 = 0;
      } else {
        if (activeElement > 1) {
          activeElement--;
          flag6 = 0;
        }
      }
    }
    if (pressnow == 4) {
      if (verticalSelector == 0) {
        volume++;
        sound.setVolume(0.01 * (float)volume);
        flag7 = 0;
      } else {
        if (activeElement < 3) {
          activeElement++;
          flag6 = 0;
        }
      }
    }
    if (pressnow == 3) {
      if (verticalSelector == 1) {
        switch (activeElement) {
          case 1:
            restartWAVrequest = 1;
            flag6 = 0;
          break;
          case 2:
            if (playState == 1) {
              playState = 0;
              pauserequest = 1;
              flag6 = 0;
            } else {
              playState = 1;
              pauserequest = 0;
              flag6 = 0;
            }
          break;
          case 3:
            exitrequest = 1;
            flag6 = 0;
            activeElement = 2;
            ESPAV_justEntered = true;
            sound.detach();
            return;
          break;
        }
      }
    }
  }
  //debug
  //Serial.println("currentanamX: " + String(currentanimX));
  //Serial.println("maxnegativeX: " + String(maxnegativeX));
  //Serial.println("animTimer: " + String(animTimer));
  //Serial.println("lastmillis: " + String(lastmillis));
  //Serial.println("volume: " + String((int)volume));
}
String getIRFilename()
{
  String filename = "/ESP_EPTD/EPTD_IR/IR_";
  filename += String(now.day()) + "_";
  filename += String(now.hour()) + "_";
  filename += String(now.minute());
  filename += ".ir";
  return filename;
}
void transmitIRFile(String path)
{
  File irFile = SD.open(path, FILE_READ);
  if (!irFile) return;

  uint32_t sampleCount = 0;
  for (int i = 0; i < 4; i++)
    sampleCount |= ((uint32_t)irFile.read()) << (8 * i);

  const uint8_t IR_CARRIER_CHANNEL = 2;
  const uint32_t IR_CARRIER_FREQ = 38000;
  const uint8_t IR_CARRIER_RES = 8;
  const uint8_t IR_DUTY = 85;

  ledcSetup(IR_CARRIER_CHANNEL, IR_CARRIER_FREQ, IR_CARRIER_RES);
  ledcAttachPin(IKtransmitter, IR_CARRIER_CHANNEL);
  ledcWrite(IR_CARRIER_CHANNEL, 0);

  uint32_t byteCount = (sampleCount + 7) / 8;
  uint8_t buf[512];
  uint32_t sampleIndex = 0;
  uint64_t nextSample = micros();

  while (byteCount > 0)
  {
    size_t chunk = irFile.read(buf, min((uint32_t)sizeof(buf), byteCount));
    byteCount -= chunk;
    for (size_t i = 0; i < chunk && sampleIndex < sampleCount; i++)
    {
      uint8_t byteVal = buf[i];
      for (int bit = 0; bit < 8 && sampleIndex < sampleCount; bit++, sampleIndex++)
      {
        while ((int64_t)(micros() - nextSample) < 0) {}
        nextSample += IR_SAMPLE_PERIOD_US;
        ledcWrite(IR_CARRIER_CHANNEL, (byteVal & (1 << bit)) ? IR_DUTY : 0);
      }
    }
  }

  ledcWrite(IR_CARRIER_CHANNEL, 0);
  ledcDetachPin(IKtransmitter);
  irFile.close();
}
void RecordIR()
{
  repairColor = TFT_DARKCYAN;
  tft.fillScreen(TFT_DARKCYAN);
  bool prepare = 1;
  int TimeOfRecord = 5;
  while (prepare)
  {
    lengthOfString[1] = String(TimeOfRecord).length() + 4;
    lengthOfString[2] = 5;
    yield();
    opros();
    if (listnow < 1)
      listnow = 1;
    if (listnow > 3)
      listnow = 3;
    if (listnow == 3)
    {
      exitflag = 1;
    }
    else
    {
      exitflag = 0;
    }
    if (!flag1)
    {
      flag1 = !flag1;
      drawBoards();
      drawSelector();
      drawString(13, 13, "Time of recording:", TFT_BLACK);
      drawString(100, 13, "Preparing", TFT_BLACK, BACKGROUND_COLOR);
      drawString(13, 35, "START", TFT_BLACK, BACKGROUND_COLOR);
      drawString(13, 112, "Exit", TFT_BLACK, BACKGROUND_COLOR);
      drawString(13, 24, String(TimeOfRecord) + " sec", TFT_BLACK);
    }
    if (TimeOfRecord <= 0)
    {
      TimeOfRecord = 1;
    }
    if (listBefore != listnow)
    {
      listBefore = listnow;
      flag1 = 0;
    }
    if (pressnow == 3 && flagpress == 0 && millis() - lastpresstimer1 > 300)
    {
      flagpress = 1;
      lastpresstimer1 = millis();
      switch (listnow)
      {
      case 2:
        prepare = 0;
        break;
      case 3:
        return;
        break;
      }
    }
    if (listnow == 1)
    {
      if (pressnow == 2 && flagpress == 0 && millis() - lastpresstimer1 > 300)
      {
        flagpress = 1;
        lastpresstimer1 = millis();
        TimeOfRecord = TimeOfRecord - 1;
        flag1 = 0;
      }
      if (pressnow == 4 && flagpress == 0 && millis() - lastpresstimer1 > 300)
      {
        flagpress = 1;
        lastpresstimer1 = millis();
        TimeOfRecord = TimeOfRecord + 1;
        flag1 = 0;
      }
    }
  }
  if (!prepare)
  {
    tft.fillScreen(TFT_DARKCYAN);
    drawBoards();
    tft.setTextSize(2);
    drawString(13, 13, "Recording IR signal...", TFT_BLACK);

    uint32_t maxSamples = ((uint32_t)TimeOfRecord * 1000000UL) / IR_SAMPLE_PERIOD_US;
    uint32_t bufBytes = (maxSamples + 7) / 8;
    uint8_t *irBuf = (uint8_t *)calloc(bufBytes, 1);
    if (!irBuf)
    {
      Dialog_message("Error", "Not enough RAM to record", 0);
      exitFunc();
      return;
    }

    uint32_t sampleIndex = 0;
    uint32_t startMillis = millis();
    uint64_t nextSample = micros();
    while (millis() - startMillis < (uint32_t)TimeOfRecord * 1000 && sampleIndex < maxSamples)
    {
      if ((int64_t)(micros() - nextSample) >= 0)
      {
        nextSample += IR_SAMPLE_PERIOD_US;
        if (!digitalRead(IKreciever))
          irBuf[sampleIndex >> 3] |= (1 << (sampleIndex & 7));
        sampleIndex++;
      }
    }

    File irFile = SD.open(getIRFilename(), FILE_WRITE);
    if (irFile)
    {
      irFile.write((uint8_t)(sampleIndex & 0xFF));
      irFile.write((uint8_t)((sampleIndex >> 8) & 0xFF));
      irFile.write((uint8_t)((sampleIndex >> 16) & 0xFF));
      irFile.write((uint8_t)((sampleIndex >> 24) & 0xFF));
      irFile.write(irBuf, (sampleIndex + 7) / 8);
      irFile.close();
    }
    free(irBuf);

    tft.fillScreen(TFT_DARKCYAN);
    drawBoards();
    tft.setTextSize(1);
    Dialog_message("SUCCESS", "IR signal recorded successfully!", 0);
    exitFunc();
    prepare = 0;
  }
}
void IRfunc()
{
  if (listnow < 0)
    listnow = 0;
  if (listnow > 2)
    listnow = 2;
  if (listnow == 2)
    exitflag = 1;
  else
    exitflag = 0;
  if (flag13 == 0)
  {
    repairColor = tft.color24to16(0x24BAC0);
    tft.fillScreen(tft.color24to16(0x24BAC0));
    drawBoards();
    flag13 = 1;
  }
  if (flag12 == 0)
  {
    lengthOfString[0] = 6;
    lengthOfString[1] = 4;
    drawSelector();
    drawString(130, 13, "IR", BLACK, BACKGROUND_COLOR);
    drawString(13, 13, "Record", BLACK, BACKGROUND_COLOR);
    drawString(13, 24, "Load", BLACK, BACKGROUND_COLOR);
    drawString(13, 112, "Exit", BLACK, BACKGROUND_COLOR);
    flag12 = 1;
  }

  if (listBefore != listnow)
  {
    listBefore = listnow;
    flag12 = 0;
  }

  if (millis() - lastpresstimer1 > 500)
  {
    if (pressnow == 3 && flagpress == 0)
    {
      flagpress = 1;
      lastpresstimer1 = millis();

      switch (listnow)
      {
      case 0:
        RecordIR();
        flag12 = 0;
        flag13 = 0;
        break;

      case 1:
      {
        String filePath = selectFileWithExtension(".ir", "Select IR signal");
        if (filePath != "")
        {
          transmitIRFile(filePath);
          flag13 = 0;
          flag12 = 0;
        }
      }
      break;

      case 2:
        exitFunc();
        break;
      }
    }
  }

  if (exitflag == 1 && pressnow == 3 && flagpress == 0)
  {
    exitFunc();
    flag12 = 0;
  }
}
void eepromsetup()
{
  byte deuiValue = EEPROM.read(0);
  byte wifiValue = EEPROM.read(1);
  uint8_t counter = 0;
  for (int i = 2; i < 38; i++) {
  WIFICRED += String(char(EEPROM.readChar(i)));
  if (char(EEPROM.readChar(i)) == '|') {
    counter++;
  }
  if(counter == 2) {
    break;
  }
  }
  Serial.println("wifi creds: " + WIFICRED);
  credsParser(WIFICRED);
  if (deuiValue == 0 || deuiValue == 1)
  {
    DEUI = deuiValue;
  }
  else
  {
    DEUI = 0;
    EEPROM.write(0, 0);
  }
  if (wifiValue <= 1)
  {
    wifimode = wifiValue;
  }
  else
  {
    wifimode = 0;
    EEPROM.write(1, 0);
  }
  EEPROM.commit();
}
//новые данные для EEPROM: SSID и пароль WIFI. размер 36 байт: 18 байт на название сети и 18 на пароль
void eepromseve()
{
  if (WIFICRED.length() > 35) {
    Serial.println("Wi-Fi credentials exceed the fixed EEPROM area; not saved.");
    return;
  }
  EEPROM.write(0, DEUI);
  EEPROM.write(1, wifimode);

  EEPROM.writeString(2, WIFICRED);
  EEPROM.commit();
}
float mapFloat(float x, float in_min, float in_max, float out_min, float out_max)
{
  return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}
void drawIcon(int16_t x, int16_t y, char c, uint16_t color, uint16_t bgColor)
{
  uint8_t index = 0;
  if (c == 'F')
    index = 1;
  if (c == 'D')
    index = 0;
  for (int b = 0; b < 16; b++)
  {
    uint16_t symb = icons[index][b];
    for (int j = 0; j < 16; j++)
    {
      if (symb & (1 << (15 - j)))
      {
        tft.drawPixel(x + j, y + b, color);
      }
      else if (bgColor != TFT_BLACK)
      {
        tft.drawPixel(x + j, y + b, bgColor);
      }
    }
  }
}
void drawString(int16_t x, int16_t y, const String &str, uint16_t color, uint16_t bgColor)
{
  if (bgColor != TFT_BLACK)
  {
    tft.setTextColor(color, bgColor);
  }
  else
  {
    tft.setTextColor(color);
  }
  tft.setCursor(x, y);
  tft.print(str);
}
int preloader()
{
  pinMode(TFT_CS, OUTPUT);
  digitalWrite(TFT_CS, 1);
  tft.init();
  tft.setSwapBytes(1);
  tft.setRotation(3);
  tft.fillScreen(BLACK);
  tft.setTextColor(TFT_WHITE);
  drawString(128, 115, "0x00", WHITE, BLACK);
  drawString(10, 59, "Dname: KsenoNODE", WHITE, BLACK);
  delay(20);
  tft.fillRect(127, 114, 32, 13, TFT_BLACK);
  drawString(128, 115, "0x10", WHITE, BLACK);
  EEPROM.begin(EEPROM_SIZE);
  tft.fillRect(127, 114, 32, 13, TFT_BLACK);
  drawString(128, 115, "0x11", WHITE, BLACK);
  eepromsetup();
  tft.fillRect(127, 114, 32, 13, TFT_BLACK);
  drawString(128, 115, "0x12", WHITE, BLACK);
  delay(20);
  tft.fillRect(127, 114, 32, 13, TFT_BLACK);
  drawString(128, 115, "0x20", WHITE, BLACK);
  int CSPins[] = {SDcs, LoRacs, nrf24l01NCS};
  for (int x : CSPins)
  {
    pinMode(x, OUTPUT);
    digitalWrite(x, 1);
  }
  tft.fillRect(127, 114, 32, 13, TFT_BLACK);
  drawString(128, 115, "0x21", WHITE, BLACK);
  delay(20);
  tft.fillRect(127, 114, 32, 13, TFT_BLACK);
  drawString(128, 115, "0x30", WHITE, BLACK);
  pinMode(IKreciever, INPUT_PULLUP);
  tft.fillRect(127, 114, 32, 13, TFT_BLACK);
  drawString(128, 115, "0x31", WHITE, BLACK);
  pinMode(IKtransmitter, OUTPUT);
  tft.fillRect(127, 114, 32, 13, TFT_BLACK);
  drawString(128, 115, "0x32", WHITE, BLACK);
  delay(50);
  tft.fillRect(127, 114, 32, 13, TFT_BLACK);
  drawString(128, 115, "0x40", WHITE, BLACK);
  sd_spi.begin(18, 19, 23, 5);
  if (!SD.begin(SDcs, sd_spi, 20000000))
  {
    tft.fillScreen(TFT_RED);
    tft.fillRect(30, 40, TFT_HEIGHT - 60, TFT_WIDTH - 80, BLACK);
    drawString(34, 44, "Preloader panic!", WHITE);
    drawString(34, 54, "SD can`t mount!", RED);
    delay(5000);
    drawString(40, 64, "RESTARTING...", WHITE);
    delay(1000);
    ESP.restart();
  }
  tft.fillRect(127, 114, 32, 13, TFT_BLACK);
  drawString(128, 115, "0x41", WHITE, BLACK);
  drawString(10, 69, "Storage size: " + String(SD.cardSize() / (1024 * 1024)) + "MB", WHITE, BLACK);
  delay(50);
  tft.fillRect(127, 114, 32, 13, TFT_BLACK);
  drawString(128, 115, "0x50", WHITE, BLACK);
  TJpgDec.setJpgScale(1);
  TJpgDec.setCallback(tft_output);
  drawJpeg("/ESP_EPTD/logo.jpg", 10, 5);
  tft.fillRect(127, 114, 32, 13, TFT_BLACK);
  drawString(128, 115, "0x51", WHITE, BLACK);
  delay(50);
  tft.fillRect(127, 114, 32, 13, TFT_BLACK);
  drawString(128, 115, "0x60", WHITE, BLACK);
  // irrecv.enableIRIn();
  tft.fillRect(127, 114, 32, 13, TFT_BLACK);
  drawString(128, 115, "0x61", WHITE, BLACK);
  // irsend.begin();
  tft.fillRect(127, 114, 32, 13, TFT_BLACK);
  drawString(128, 115, "0x62", WHITE, BLACK);
  delay(50);
  tft.fillRect(127, 114, 32, 13, TFT_BLACK);
  drawString(128, 115, "0x70", WHITE, BLACK);
  if (!rtc.begin())
  {
    tft.fillScreen(TFT_RED);
    tft.fillRect(30, 40, TFT_HEIGHT - 60, TFT_WIDTH - 80, BLACK);
    drawString(34, 44, "Preloader panic!", WHITE);
    drawString(34, 54, "RTC is not connected!", RED);
    delay(5000);
    drawString(40, 64, "RESTARTING...", WHITE);
    delay(1000);
    ESP.restart();
  }
  tft.fillRect(127, 114, 32, 13, TFT_BLACK);
  drawString(128, 115, "0x71", WHITE, BLACK);
  delay(50);
  drawString(10, 79, "free Heap: " + String(ESP.getFreeHeap() / 1024) + "/" + String(ESP.getHeapSize() / 1024) + "KB", WHITE, BLACK);
  drawString(10, 89, "Chip model: " + String(ESP.getChipModel()), WHITE, BLACK);
  drawString(10, 99, "CPU FREQ: " + String(ESP.getCpuFreqMHz()), WHITE, BLACK);
  delay(1500);
  tft.fillRect(127, 114, 32, 13, TFT_BLACK);
  drawString(128, 115, "0x80", WHITE, BLACK);
  delay(50);
  //sound.begin();
  delay(100);
  drawString(128, 115, "0x90", WHITE, BLACK);
  delay(50);
  //lua_State *L = luaL_newstate();
 // if (L == nullptr) {
  //  drawString(10, 109, "LUA VM: error", WHITE, BLACK);
   // delay(4000);
  //} else {
    //drawString(10, 109, "LUA VM: OK", TFT_GREEN, BLACK);
 // }
  delay(50);
  drawString(128, 115, "0x91", WHITE, BLACK);
  delay(50);
  //luaL_openlibs(L);
  delay(50);
  drawString(128, 115, "0x92", WHITE, BLACK);
  tft.fillRect(127, 114, 32, 13, TFT_BLACK);
  drawString(128, 115, "WW", GREEN, BLACK);
  delay(1500);
  return 0;
}
/*void testLuaApp()
{
    AppManifest manifest;

    String error;

    if (!KLSParser::parse(
            "/apps/test/test.kls",
            manifest,
            error))
    {
        Serial.println(
            "KLS ERROR: " + error
        );

        return;
    }

    Serial.println(
        "KLS loaded: " +
        manifest.name
    );

    LuaApp app;

    if (!app.init(manifest))
    {
        Serial.println(
            "LuaApp initialization failed"
        );

        return;
    }

    app.run();

    app.exit();
}
    */
void startSDServer() {
  static bool isRegistered = 0;
  if (!isRegistered) {
  server.on("/", handleRoot);
  server.on("/list", handleList);
  server.on("/download", handleDownload);
  server.on("/delete", handleDelete);
  server.on("/createfolder", handleCreateFolder);
  server.on("/upload", HTTP_POST, []() { server.send(200, "text/plain", "OK"); }, handleUpload);
  isRegistered = 1;
  }
  server.begin();
}
void setup()
{
  Serial.begin(9600);
  preloader();
  if (!rtc.isrunning())
  {
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }
  now = rtc.now();
  setSystemTime(now.year(), now.month(), now.day(), now.hour(), now.minute(), now.second());
  //testLuaApp();
  applyWiFiMode();
  if (wifimode == 0 && ssid.length() > 0) {
    uint8_t attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) {
      esp_task_wdt_reset();
      vTaskDelay(pdMS_TO_TICKS(250));
      attempts++;
    }
  }
  startSDServer();
}
void credsParser(String RAWstr) {
  int firstSeparator = RAWstr.indexOf("|");
  int lastSeparator = RAWstr.lastIndexOf("|");
  if (firstSeparator < 0 || lastSeparator <= firstSeparator) return;
  ssid = RAWstr.substring(0, firstSeparator);
  password = RAWstr.substring(firstSeparator + 1, lastSeparator);
  WIFICRED = ssid + "|" + password + "|";
}

// The fixed EEPROM credential area stores credentials for the selected Wi-Fi mode.
// Switching between Client and AP replaces this one credential pair.
void applyWiFiMode() {
  WiFi.disconnect(true, true);
  delay(100);
  if (wifimode == 1) {
    WiFi.mode(WIFI_AP);
    if (ssid.length() > 0) {
      const char *apPassword = (password.length() >= 8) ? password.c_str() : nullptr;
      WiFi.softAP(ssid.c_str(), apPassword);
    }
  } else {
    WiFi.mode(WIFI_STA);
    if (ssid.length() > 0) WiFi.begin(ssid.c_str(), password.c_str());
  }
}
void WIFIsettings() {
    if (listnow < 0) {listnow = 0;}
    if (listnow > 6) {listnow = 6;}
    if (listnow == 6) {exitflag = 1;} else {exitflag = 0;}
    if (!flag1) {
      repairColor = TFT_DARKCYAN;
      tft.fillScreen(TFT_DARKCYAN);
      drawBoards();
      flag1 = !flag1;
    }
    if (!flag2) {
      lengthOfString[0] = 9;
      lengthOfString[1] = 22;
      lengthOfString[2] = 17;
      lengthOfString[3] = 15;
      lengthOfString[4] = 21;
      lengthOfString[5] = 10;
      drawSelector();
      drawString(120, 13, "WIFI", BLACK, WHITE);
      drawString(13, 13, "Reconnect", BLACK, BACKGROUND_COLOR);
      drawString(13, 24, "Import CREDS from file", BLACK, BACKGROUND_COLOR);
      drawString(13, 35, (wifimode == 1) ? "Set AP name/pass" : "Set Wi-Fi name/pass", BLACK, BACKGROUND_COLOR);
      drawString(13, 46, "Network scanner", BLACK, BACKGROUND_COLOR);
      drawString(13, 57, "Connector information", BLACK, BACKGROUND_COLOR);
      drawString(13, 68, String("Mode: ") + ((wifimode == 1) ? "Access Point" : "Client"), BLACK, BACKGROUND_COLOR);
      drawString(13, 79, "SSID: " + ssid, BLACK, BACKGROUND_COLOR);
      drawString(13, 112, "Exit", BLACK, BACKGROUND_COLOR);
      flag2 = !flag2;
    }
    if (listnow != listBefore)
  {
    flag2 = 0;
    listBefore = listnow;
  }
  if (flagpress == 0 && millis() - lastpresstimer1 > 500)
  {
    lastpresstimer1 = millis();
    if (pressnow == 1) {
      listnow--;
    }
    if (pressnow == 5) {
      listnow++;
    }
    if (pressnow == 3) {
    if (listnow == 0) {
      if (ssid == "" || password == "") {
        Dialog_message("Error", "Credential is empty", 0);
        ZeroFlags();
        WIFIsettings();
        return;
      }
      tft.fillScreen(TFT_WHITE);
      drawBoards();
      tft.setTextSize(2);
      drawString(8, 40, "Connecting...", BLACK);
      applyWiFiMode();
      uint32_t startconnecting = millis();
      while (((wifimode == 0 && WiFi.status() != WL_CONNECTED) || (wifimode == 1 && WiFi.softAPIP() == IPAddress(0,0,0,0))) && millis() - startconnecting < 5000) {
        esp_task_wdt_reset();
        vTaskDelay(pdMS_TO_TICKS(50));
      }
      if ((wifimode == 0 && WiFi.status() != WL_CONNECTED) || (wifimode == 1 && WiFi.softAPIP() == IPAddress(0,0,0,0))) {
        tft.fillScreen(TFT_RED);
        drawBoards();
        drawString(13, 40, "Connect FAILED!", BLACK);
        tft.setTextSize(1);
        ZeroFlags();
        delay(1500);
      }
      if ((wifimode == 0 && WiFi.status() == WL_CONNECTED) || (wifimode == 1 && WiFi.softAPIP() != IPAddress(0,0,0,0))) {
        tft.fillScreen(TFT_GREEN);
        drawBoards();
        drawString(13, 40, "CONNECTED!", BLACK);
        tft.setTextSize(1);
        ZeroFlags();
        delay(1000);
      }
    }
    if (listnow == 1) {
      if (wifimode == 1) {
        Dialog_message("Access Point", "Credential import is available in Client mode only.", 0);
        ZeroFlags();
        WIFIsettings();
        return;
      }
      File wificredsfile = SD.open("/wificreds.txt", FILE_READ);
      String rawstr = "";
      while(wificredsfile.available()) {
        rawstr += wificredsfile.read();
      }
      if (rawstr.indexOf("|") == -1 || rawstr.length() < 9) {
        Dialog_message("Invalid credential!", "The credentials do not contain the ' | ' separator or are too short.", 0);
        exitFunc();
        selectorfunc = 21;
        WIFIsettings();
      } else {
        credsParser(rawstr);
        Dialog_message("Success!", "Network credentials have been entered; click the 'Reconnect' button.", 0);
        ZeroFlags();
        WIFIsettings();
      }
    }
    if (listnow == 2) {
      keyboardActive = 1;
      flag33 = false;
      ssid = keyboard((wifimode == 1) ? "enter AP name" : "enter Wi-Fi SSID");
      delay(500);
      opros();
      flag33 = false;
      keyboardActive = 1;
      password = keyboard((wifimode == 1) ? "enter AP pass" : "enter Wi-Fi pass");
      WIFICRED = ssid + "|" + password + "|";
      if (ssid.length() == 0 || WIFICRED.length() > 35 || (wifimode == 1 && password.length() > 0 && password.length() < 8)) {
        Dialog_message("Invalid credentials", "Name/pass too long or invalid AP password", 0);
      } else {
        eepromseve();
        Dialog_message("Saved", "Credentials saved. Select Reconnect to apply.", 0);
      }
      ZeroFlags();
      WIFIsettings();
    }
    if (listnow == 3) {
      if (wifimode == 1) {
        Dialog_message("Access Point", "Network scan requires Client mode. Switch mode first.", 0);
        ZeroFlags();
        WIFIsettings();
        return;
      }
      exitrequest = 0;
      while (!exitrequest) {
        static int Ycursor = 0;
        opros();
        static uint8_t page = 0;
        if (!flag8) {
          tft.fillScreen(tft.color24to16(0x1C1C1E));
          tft.setTextColor(tft.color24to16(0xC6FF00));
          tft.fillRoundRect(0, 0, TFT_HEIGHT, 11, 5, tft.color24to16(0x1C1C1E));
          tft.drawCentreString("NeTwOrK ScAnNeR", 80, 2, 1);
          flag8 = !flag8;
        }
        if (!flag9) {
          WiFi.disconnect();
          WiFi.mode(WIFI_STA);
          WiFi.scanNetworks(true);
          drawString(13, 20, "Scanning...", tft.color24to16(0xC6FF00), tft.color24to16(0x1C1C1E));
          uint32_t timer = millis();
          tft.fillRect(13, 32, TFT_HEIGHT - 26, 18, BACKGROUND_COLOR);
          int x = 15;
          while(WiFi.scanComplete() < 1) {
            if (millis() - timer > 30) {
              timer = millis();
              if (x + 25 >= 130) {
                tft.fillRect(x, 34, 25, 14, BACKGROUND_COLOR);
                x = 15;
              }
              tft.fillRect(x, 34, 15, 14, BACKGROUND_COLOR);
              x += 5;
              tft.fillRect(x, 34, 15, 14, tft.color24to16(0xC6FF00));
            }
          }
          flag9 = !flag9;
        }
        joystick();
        static uint8_t totalpages = 0;
        if (!flag35 && WiFi.scanComplete() % 8 != 0) {
          totalpages = WiFi.scanComplete() / 8;
          flag35 = !flag35;
          totalpages++;
        } else if (!flag35) {
          flag35 = !flag35;
          totalpages = WiFi.scanComplete() / 8;
        }
        if (!flag14) {
          flag14 = !flag14;
          tft.fillScreen(tft.color24to16(0xC6FF00));
          tft.fillRoundRect(0, 0, TFT_HEIGHT, 11, 5, tft.color24to16(0x1C1C1E));
          tft.setTextColor(tft.color24to16(0x1C1C1E));
          tft.setTextColor(tft.color24to16(0xC6FF00));
          tft.drawCentreString("NeTwOrK ScAnNeR", 80, 2, 1);
          for (int j = 0; j < 8; j++) {
            tft.drawRect(11, 11 + (13 * j), TFT_HEIGHT - 22, 13, tft.color24to16(0x1C1C1E));
          }
          Serial.println("total wi-fi networks:" + String(WiFi.scanComplete()));
          Serial.println("total pages: " + String(totalpages));
          }
          if (!flag10) {
            for (int i = 0 + (8 * page); i < 8 + (8 * page); i++) {
              Serial.println("page number: " + String(page));
              drawString(13, 13 + (13 * (i % 8)), WiFi.SSID(i), tft.color24to16(0x1C1C1E));
            }
              flag10 = !flag10;
            }
            if (!flag11) {
              tft.fillRect(0, 13, 10, 100, tft.color24to16(0xC6FF00));
              tft.fillCircle(6, 16 + (13 * Ycursor), 3, tft.color24to16(0x1C1C1E));
              flag11 = !flag11;
            }
            if (millis() - lastpresstimer1 > 200) {
              lastpresstimer1 = millis();
              if (pressnow == 5) {
                if (Ycursor != 7) {
                Ycursor++;
                flag11 = 0;
                } else {
                  if ((page + 1) <= (totalpages - 1)) {
                    page++;
                    flag8 = 0;
                    flag10 = 0;
                    flag11 = 0;
                    flag14 = 0;
                    Ycursor = 0;
                  }
                }
              }
              if (pressnow == 1) {
                if (Ycursor != 0) {
                Ycursor--;
                flag11 = 0;
                } else {
                  if (page != 0) {
                    page--;
                    flag8 = 0;
                    flag10 = 0;
                    flag11 = 0;
                    flag14 = 0;
                    Ycursor = 7;
                  }
                }
              }
              if (pressnow == 4) {
                while (pressnow != 2) {
                  joystick();
                  if (!flag15) {
                    tft.fillRect(10, 10, TFT_HEIGHT - 20, 13, tft.color24to16(0xC6FF00));
                    tft.drawRect(9, 9, TFT_HEIGHT - 18, 15, TFT_BLACK);
                    tft.fillRect(10, 24, TFT_HEIGHT - 20, TFT_WIDTH - 44, tft.color24to16(0x1C1C1E));
                    tft.drawRect(9, 24, TFT_HEIGHT - 18, 95, TFT_BLACK);
                    tft.drawCentreString(WiFi.SSID(Ycursor + (8 * page)), 80, 12, 1);
                    drawString(13, 26, "SSID: " + WiFi.SSID(Ycursor + (8 * page)), tft.color24to16(0xC6FF00));
                    drawString(13, 37, "BSSID: " + WiFi.BSSIDstr(Ycursor + (8 * page)), tft.color24to16(0xC6FF00));
                    drawString(13, 48, "RSSI: " + String(WiFi.RSSI(Ycursor + (8 * page))) + "dBm", tft.color24to16(0xC6FF00));
                    drawString(13, 59, "Channel: " + String(WiFi.channel(Ycursor + (8 * page))), tft.color24to16(0xC6FF00));
                    drawString(13, 70, "Sec. lvl: " + String((WiFi.encryptionType(Ycursor + (8 * page)) == 0) ? "OPEN" :
                                                      (WiFi.encryptionType(Ycursor + (8 * page)) == 1) ? "WEP" :
                                                      (WiFi.encryptionType(Ycursor + (8 * page)) == 2) ? "WPA_PSK" :
                                                      (WiFi.encryptionType(Ycursor + (8 * page)) == 3) ? "WPA2_PSK" :
                                                      (WiFi.encryptionType(Ycursor + (8 * page)) == 4) ? "WPA_WPA2_PSK" :
                                                      (WiFi.encryptionType(Ycursor + (8 * page)) == 5) ? "EAP" :
                                                      (WiFi.encryptionType(Ycursor + (8 * page)) == 6) ? "WPA3_PSK" :
                                                      (WiFi.encryptionType(Ycursor + (8 * page)) == 7) ? "WPA2_WPA3_PSK" :
                                                      (WiFi.encryptionType(Ycursor + (8 * page)) == 8) ? "WAPI" :
                                                      (WiFi.encryptionType(Ycursor + (8 * page)) == 9) ? "WPA3_ENT_192" : "UNKNOWN"), tft.color24to16(0xC6FF00));
                    flag15 = !flag15;
                  }
                }
                lastpresstimer1 = millis();
                flag8 = 0;
                flag10 = 0;
                flag11 = 0;
                flag14 = 0;
                flag15 = 0;
              }
              if (pressnow == 2) {
                exitrequest = 1;
                ZeroFlags();
              }
              if (pressnow == 3) {
                String ssid = WiFi.SSID(Ycursor + (8 * page));
                keyboardActive = 1;
                String password = keyboard("enter password");
                WIFICRED = ssid + "|" + password + "|";
                eepromseve();
                exitrequest = 1;
                break;
              }
            }
          }
        }
        if (listnow == 4) {
          exitrequest = 0;
          while (!exitrequest) {
            opros();
            if (!flag8) {
          tft.fillScreen(tft.color24to16(0x606C38));
          tft.fillRoundRect(0, 0, TFT_HEIGHT, 11, 5, tft.color24to16(0xFEFAE0));
          tft.setTextColor(tft.color24to16(0x606C38));
          tft.drawCentreString("CoNnEcToR InFoRmAtIoN", 80, 2, 1);
          flag8 = !flag8;
            }
            if ((wifimode == 0 && WiFi.status() != WL_CONNECTED) || (wifimode == 1 && WiFi.softAPIP() == IPAddress(0,0,0,0))) {
              Dialog_message("connection is missing", "The connection data is missing or the data is incorrect", 0);
              exitrequest = 1;
              ZeroFlags();
            } else {
              if (!flag9) {
              drawString(10, 13, "SSID: " + ((wifimode == 1) ? WiFi.softAPSSID() : WiFi.SSID()), tft.color24to16(0xFEFAE0));
              drawString(10, 24, "BSSID: " + ((wifimode == 1) ? WiFi.softAPmacAddress() : WiFi.BSSIDstr()), tft.color24to16(0xFEFAE0));
              drawString(10, 35, "password: " + password, tft.color24to16(0xFEFAE0));
              drawString(10, 46, "my MAC: " + WiFi.macAddress(), tft.color24to16(0xFEFAE0));
              drawString(10, 57, "local IP: " + ((wifimode == 1) ? WiFi.softAPIP().toString() : WiFi.localIP().toString()), tft.color24to16(0xFEFAE0));
              drawString(10, 68, "GatewayIP: " + ((wifimode == 1) ? WiFi.softAPIP().toString() : WiFi.gatewayIP().toString()), tft.color24to16(0xFEFAE0));
              drawString(10, 79, "subnetMask: " + WiFi.subnetMask().toString(), tft.color24to16(0xFEFAE0));
              drawString(10, 90, "DNS: " + WiFi.dnsIP().toString(), tft.color24to16(0xFEFAE0));
              flag9 = !flag9;
            }
              if (millis() - lastpresstimer1 > 500 && pressnow == 2) {
                exitrequest = 1;
                ZeroFlags();
              }
            }
          }
        }
      }
    }
    if (listnow == 5) {
      int selectedMode = Dialog_message("Wi-Fi mode", "Choose network mode", 2, "Client", "AP");
      if (selectedMode == 1 || selectedMode == 2) {
        byte oldMode = wifimode;
        byte newMode = (selectedMode == 2) ? 1 : 0;
        if (newMode != oldMode) {
          wifimode = newMode;
          keyboardActive = 1;
          flag33 = false;
          ssid = keyboard((wifimode == 1) ? "enter AP name" : "enter Wi-Fi SSID");
          delay(300);
          opros();
          flag33 = false;
          keyboardActive = 1;
          password = keyboard((wifimode == 1) ? "enter AP pass" : "enter Wi-Fi pass");
          WIFICRED = ssid + "|" + password + "|";
          if (ssid.length() == 0 || WIFICRED.length() > 35 || (wifimode == 1 && password.length() > 0 && password.length() < 8)) {
            wifimode = oldMode;
            Dialog_message("Invalid credentials", "Mode not changed; check name and password", 0);
          } else {
            eepromseve();
            applyWiFiMode();
            Dialog_message("Wi-Fi mode", (wifimode == 1) ? "Access Point enabled" : "Client mode enabled", 0);
          }
        }
      }
      ZeroFlags();
      flag2 = 0;
      WIFIsettings();
      return;
    }
    if (exitflag == 1 && flagpress == 0)
  {
    exitFunc();
  }
}
void setSystemTime(int year, int month, int day, int hour, int minute, int second)
{
  struct tm tm;
  tm.tm_year = year - 1900;
  tm.tm_mon = month - 1;
  tm.tm_mday = day;
  tm.tm_hour = hour;
  tm.tm_min = minute;
  tm.tm_sec = second;
  time_t t = mktime(&tm);
  struct timeval now = {.tv_sec = t};
  settimeofday(&now, NULL);
}
void initSDCardFolders()
{
  const char *folders[] = {"/ir", "/rfid", "/nrf24", "/lora", "/subghz", "/scripts", "/config", "/temp", "/tags"};
  for (int i = 0; i < 9; i++)
  {
    if (!SD.exists(folders[i]))
    {
      if (SD.mkdir(folders[i]))
      {
        Serial.println("Created folder: " + String(folders[i]));
      }
      else
      {
        Serial.println("Failed to create folder: " + String(folders[i]));
      }
    }
  }
}
void basedDEUI()
{
  if (!flag1)
  {
    tft.fillScreen(0xF3EC);
    drawBoards();
    flag1 = 1;
  }
  if (!flag2)
  {
    lengthOfString[0] = 9;
    lengthOfString[1] = 8;
    lengthOfString[2] = 6;
    drawSelector();
    drawString(120, 13, "Main", BLACK, BACKGROUND_COLOR);
    drawString(13, 13, "Functions", BLACK, BACKGROUND_COLOR);
    drawString(13, 24, "Settings", BLACK, BACKGROUND_COLOR);
    drawString(13, 35, "K-File", BLACK, BACKGROUND_COLOR);
    tft.fillRect(13, 101, 70, 10, 0xF3EC);
    tft.drawRect(13, 101, 39, 11, 0xFFFF);
    drawString(18, 103, formatTime(now.hour(), now.minute()), WHITE, 0xF3EC);
    flag2 = 1;
  }
}
void ksenoDEUI()
{
  if (!flag1)
  {
    drawJpeg("/ESP_EPTD/EPTD_WALLPAPERS/1.jpg", 0, 0);
    flag1 = 1;
  }
  if (!flag2)
  {
    tft.fillRoundRect(10, 3, TFT_HEIGHT - 20, 14, 5, TFT_LIGHTGREY);
    if (listnow == 0)
    {
      tft.fillRoundRect(15, 30, 60, 14, 5, TFT_GREEN);
      tft.fillRoundRect(15, 50, 60, 14, 5, TFT_DARKGREY);
      tft.fillRoundRect(15, 70, 44, 14, 5, TFT_DARKGREY);
    }
    if (listnow == 1)
    {
      tft.fillRoundRect(15, 30, 60, 14, 5, TFT_DARKGREY);
      tft.fillRoundRect(15, 50, 60, 14, 5, TFT_GREEN);
      tft.fillRoundRect(15, 70, 44, 14, 5, TFT_DARKGREY);
    }
    if (listnow == 2)
    {
      tft.fillRoundRect(15, 30, 60, 14, 5, TFT_DARKGREY);
      tft.fillRoundRect(15, 50, 60, 14, 5, TFT_DARKGREY);
      tft.fillRoundRect(15, 70, 44, 14, 5, TFT_GREEN);
    }
    drawString(17, 32, "Functions", BLACK);
    drawString(17, 52, "Settings", BLACK);
    drawString(17, 72, "K-File", BLACK);
    drawString(15, 5, String(now.day()) + String(months[now.month() - 1]), BLACK);
    drawString(52, 5, formatTime(now.hour(), now.minute()) + " " + String(daysOfTheWeek[now.dayOfTheWeek()]), BLACK);
    int ostatok = (int)mapFloat(batteryVoltage, 3.500, 4.200, 0, 18);
    int ostatokPercents = mapFloat(batteryVoltage, 3.500, 4.200, 0, 100);
    tft.fillRectHGradient(108, 7, 18, 5, TFT_RED, TFT_GREEN); //временно вместо 18 убрал ostatok
    tft.drawRect(107, 6, 20, 6, BLACK);
    drawString(129, 5, "99%", BLACK); //временно заменил String(ostatokPercents) на 99
    tft.fillRoundRect(10, 100, 62, 14, 5, TFT_LIGHTGREY);
    if (WiFi.status() == WL_CONNECTED) {
      if (WiFi.RSSI() > -60) {
        drawJpeg("/ESP_EPTD/EPTD_ICONS/wifi/highConnection.jpg", 12, 101);
      }
      if (WiFi.RSSI() < -60 && WiFi.RSSI() > -75) {
        drawJpeg("/ESP_EPTD/EPTD_ICONS/wifi/midConnection.jpg", 12, 101);
      }
      if (WiFi.RSSI() < -75) {
        drawJpeg("/ESP_EPTD/EPTD_ICONS/wifi/lowConnection.jpg", 12, 101);
      }
    } else {
      drawJpeg("/ESP_EPTD/EPTD_ICONS/wifi/noConnection.jpg", 12, 101);
    }
    drawString(29, 103, "RSSI" + String(WiFi.RSSI()), TFT_BLACK);
    flag2 = 1;
  }
  if (millis() - lastpresstimer1 > 20000) {
    for (int i = 0; i < 25; i++) {
      tft.fillRoundRect(15 - (i * 2), 30 + (listnow * 20) - (5 * i), 10 + (i * 10), 11 + (i * 15), 5 + (i * 2), TFT_LIGHTGREY);
      delay(25);
    }
    tft.fillScreen(TFT_BLACK);
    //60x48
static int V_x = 2;
static int V_y = 3;
static int X = random(0, 160 - 60);
static int Y = random(0, 128 - 48);
static uint32_t animtimer = 0;
while (pressnow == 0) {
    opros();
    if (millis() - animtimer > 32) {
        animtimer = millis();
        tft.fillRect(X, Y, 60, 48, TFT_BLACK);
        X += V_x;
        Y += V_y;
        if (X + 60 >= 160 && V_x > 0) {
            X = 160 - 60;
            V_x = -V_x;
        }
        if (X <= 0 && V_x < 0) {
            X = 0;
            V_x = -V_x;
        }
        if (Y + 48 >= 128 && V_y > 0) {
            Y = 128 - 48;
            V_y = -V_y;
        }
        if (Y <= 0 && V_y < 0) {
            Y = 0;
            V_y = -V_y;
        }

        drawJpeg("/ESP_EPTD/logo.jpg", X, Y);
    }
}
lastpresstimer1 = millis();
    flag1 = 0;
    flag2 = 0;
  }
}
void mainmenu()
{
  opros();
  if (listnow < 0)
    listnow = 0;
  if (listnow >= 3)
    listnow = 2;
  switch (DEUI)
  {
  case 0:
    basedDEUI();
    break;
  case 1:
    ksenoDEUI();
    break;
  }
  if (listnow != listBefore)
  {
    flag2 = 0;
    listBefore = listnow;
  }
  if (millis() - lastpresstimer1 > 1000)
  {
    if (pressnow == 3)
    {
      lastpresstimer1 = millis();
      if (listnow == 0)
      {
        flag3 = 0;
        flag4 = 0;
        selectorfunc = 1;
        clearArrLen();
      }
      else if (listnow == 1)
      {
        selectorfunc = 2;
        clearArrLen();
      }
      else if (listnow == 2)
      {
        flag5 = 0;
        flag7 = 0;
        selectorfunc = 3;
        clearArrLen();
      }
      listnow = 0;
    }
  }
}
void clearArrLen()
{
  ZeroFlags();
  for (int i = 0; i < 10; i++)
  {
    lengthOfString[i] = 0;
  }
}
void drawBoards(int colorA, int colorB)
{
  tft.drawRect(3, 3, TFT_HEIGHT - 6, TFT_WIDTH - 6, tft.color24to16(colorA));
  tft.drawRect(5, 5, TFT_HEIGHT - 11, TFT_WIDTH - 11, tft.color24to16(colorB));
}
void Functions()
{
  if (listnow > 5)
    listnow = 5;
  if (listnow == 5)
    exitflag = 1;
  else
    exitflag = 0;
  if (flag3 == 0)
  {
    tft.fillScreen(0xB8F7);
    drawBoards();
    flag3 = 1;
  }
  if (flag4 == 0)
  {
    lengthOfString[0] = 9;
    lengthOfString[1] = 12;
    lengthOfString[2] = 15;
    lengthOfString[3] = 5;
    lengthOfString[4] = 8;
    drawSelector();
    drawString(80, 13, "Functions", BLACK, BACKGROUND_COLOR);
    drawString(13, 13, "433 Radio", BLACK, BACKGROUND_COLOR);
    drawString(13, 24, "IR rec/trans", BLACK, BACKGROUND_COLOR);
    drawString(13, 35, "Timer/Stopwatch", BLACK, BACKGROUND_COLOR);
    drawString(13, 46, "Wi-Fi", BLACK, BACKGROUND_COLOR);
    drawString(13, 57, "nrf24l01", BLACK, BACKGROUND_COLOR);
    drawString(13, 112, "Exit", BLACK, BACKGROUND_COLOR);
    flag4 = 1;
  }
  if (listnow != listBefore)
  {
    flag3 = 1;
    flag4 = 0;
    listBefore = listnow;
  }
  if (millis() - lastpresstimer1 > 750) {
  if (pressnow == 3)
  {
    lastpresstimer1 = millis();
    switch (listnow)
    {
    case 0:
      selectorfunc = 5;
      break;
    case 1:
      selectorfunc = 6;
      break;
    case 2:
      selectorfunc = 7;
      break;
    case 3:
      selectorfunc = 8;
      ZeroFlags();
      break;
    case 4:
      selectorfunc = 10;
      break;
    }
    listnow = 0;
  }
}
  if (exitflag == 1 && pressnow == 3 && flagpress == 0)
  {
    exitFunc();
  }
}
void exitFunc()
{
  tft.flush();
  flagpress = 0;
  listBefore = -1;
  ZeroFlags();
  listnow = 0;
  selectorfunc = 0;
  exitflag = 0;
  lastpresstimer1 = millis();
  clearArrLen();
}
void ZeroFlags()
{
  flag1 = 0;
  flag2 = 0;
  flag3 = 0;
  flag4 = 0;
  flag5 = 0;
  flag6 = 0;
  flag7 = 0;
  flag8 = 0;
  flag10 = 0;
  flag11 = 0;
  flag12 = 0;
  flag13 = 0;
  flag14 = 0;
  flag15 = 0;
  flag16 = 0;
  flag17 = 0;
  flag18 = 0;
  flag19 = 0;
  flag20 = 0;
  flag21 = 0;
  flag22 = 0;
  flag23 = 0;
  flag24 = 0;
  flag25 = 0;
  flag26 = 0;
  flag27 = 0;
  flag28 = 0;
  flag29 = 0;
  flag30 = 0;
  flag32 = 0;
  flag33 = 0;
  flag34 = 0;
  flag35 = 0;
  firstRunpsTD = true;
  firstRunsTD = true;
}
/*void shablon() {
  if (flag12 == 0) {
    tft.fillScreen(0x24BAC0);
    drawBoards();
    drawString(135, 13, "", BLACK, BACKGROUND_COLOR);
    drawString(13, 13, "listening to the broadcast", BLACK, BACKGROUND_COLOR);
    drawString(13, 24, "Broadcasting", BLACK, BACKGROUND_COLOR);
    drawString(13, 35, "Record the broadcast on SD card", BLACK, BACKGROUND_COLOR);
    drawString(13, 112, "Exit", BLACK, BACKGROUND_COLOR);
    flag12 = 1;
  }
  if (listBefore != listnow) {
    listBefore = listnow;
    flag12 = 0;
  }
  if (exitflag == 1 && pressnow == 3 && flagpress == 0) {
        exitFunc();
    }
}*/
void radio433func()
{
  static uint8_t screenMode = 0; // 0=menu, 1=receive, 2=receive and log
  static bool loraReady = false;
  static String lastPacket = "";
  static int lastPacketRssi = 0;
  static float lastPacketSnr = 0.0f;
  static uint32_t lastPacketCount = 0;

  auto initLoRa = [&]() -> bool {
    if (loraReady) return true;
    digitalWrite(SDcs, HIGH);
    digitalWrite(LoRacs, HIGH);
    LoRa_spi.begin(14, 17, 13, LoRacs);
    LoRa_spi.setDataMode(SPI_MODE0);
    LoRa.setSPI(LoRa_spi);
    LoRa.setPins(LoRacs, -1, LoRaDIO0);
    if (!LoRa.begin(433E6)) return false;
    LoRa.setSpreadingFactor(7);
    LoRa.setSignalBandwidth(125E3);
    LoRa.setCodingRate4(5);
    LoRa.setTxPower(14);
    loraReady = true;
    return true;
  };

  if (screenMode == 0) {
    if (listnow < 0) listnow = 0;
    if (listnow > 3) listnow = 3;
    exitflag = (listnow == 3);

    if (!flag12) {
      tft.fillScreen(0x24BAC0);
      drawBoards();
      drawSelector();
      drawString(130, 13, "433 Radio", BLACK, BACKGROUND_COLOR);
      drawString(13, 13, "Receive packets", BLACK, BACKGROUND_COLOR);
      drawString(13, 24, "Send message", BLACK, BACKGROUND_COLOR);
      drawString(13, 35, "Receive + save SD", BLACK, BACKGROUND_COLOR);
      drawString(13, 112, "Exit", BLACK, BACKGROUND_COLOR);
      flag12 = 1;
    }

    if (listBefore != listnow) {
      listBefore = listnow;
      flag12 = 0;
    }

    if (pressnow == 3 && flagpress == 0 && millis() - lastpresstimer1 > 300) {
      flagpress = 1;
      lastpresstimer1 = millis();

      if (listnow == 3) {
        if (loraReady) LoRa.idle();
        screenMode = 0;
        exitFunc();
        flag12 = 0;
        return;
      }

      if (!initLoRa()) {
        Dialog_message("LoRa error", "SX1278 not detected. Check wiring and power.", 0);
        ZeroFlags();
        flag12 = 0;
        return;
      }

      if (listnow == 0 || listnow == 2) {
        screenMode = (listnow == 0) ? 1 : 2;
        lastPacket = "";
        lastPacketCount = 0;
        if (screenMode == 2 && !SD.exists("/lora")) SD.mkdir("/lora");
        LoRa.receive();
        flag12 = 0;
        ZeroFlags();
        return;
      }

      if (listnow == 1) {
        keyboardActive = 1;
        flag33 = false;
        String message = keyboard("LoRa message");
        if (message.length() > 0) {
          LoRa.idle();
          LoRa.beginPacket();
          LoRa.print(message);
          bool sent = (LoRa.endPacket() == 1);
          Dialog_message(sent ? "LoRa sent" : "LoRa error",
                         sent ? "Message transmitted" : "Transmission failed", 0);
        }
        LoRa.receive();
        ZeroFlags();
        flag12 = 0;
        return;
      }
    }

    if (exitflag == 1 && pressnow == 3 && flagpress == 0) {
      exitFunc();
      flag12 = 0;
    }
    return;
  }

  if (!flag12) {
    tft.fillScreen(0x24BAC0);
    drawBoards();
    drawString(130, 13, (screenMode == 1) ? "LoRa RX" : "LoRa RX + SD", BLACK, BACKGROUND_COLOR);
    drawString(13, 24, "Waiting for packets...", BLACK, BACKGROUND_COLOR);
    drawString(13, 112, "Left: back", BLACK, BACKGROUND_COLOR);
    flag12 = 1;
  }

  int packetSize = LoRa.parsePacket();
  if (packetSize > 0) {
    String packet = "";
    while (LoRa.available()) packet += (char)LoRa.read();
    lastPacket = packet;
    lastPacketRssi = LoRa.packetRssi();
    lastPacketSnr = LoRa.packetSnr();
    lastPacketCount++;

    if (screenMode == 2) {
      File logFile = SD.open("/lora/rx.log", FILE_APPEND);
      if (logFile) {
        logFile.print("RSSI=");
        logFile.print(lastPacketRssi);
        logFile.print(" SNR=");
        logFile.print(lastPacketSnr, 1);
        logFile.print(" MSG=");
        logFile.println(lastPacket);
        logFile.close();
      }
    }

    tft.fillRect(8, 24, 144, 84, 0x24BAC0);
    drawString(13, 24, "Packets: " + String(lastPacketCount), BLACK, BACKGROUND_COLOR);
    drawString(13, 35, "RSSI: " + String(lastPacketRssi) + " dBm", BLACK, BACKGROUND_COLOR);
    drawString(13, 46, "SNR: " + String(lastPacketSnr, 1) + " dB", BLACK, BACKGROUND_COLOR);
    drawString(13, 57, "Message:", BLACK, BACKGROUND_COLOR);
    drawString(13, 68, lastPacket.substring(0, 21), BLACK, BACKGROUND_COLOR);
    if (lastPacket.length() > 21) drawString(13, 79, lastPacket.substring(21, 42), BLACK, BACKGROUND_COLOR);
    if (lastPacket.length() > 42) drawString(13, 90, lastPacket.substring(42, 63), BLACK, BACKGROUND_COLOR);
  }

  if (pressnow == 2 && flagpress == 0 && millis() - lastpresstimer1 > 250) {
    flagpress = 1;
    lastpresstimer1 = millis();
    LoRa.idle();
    screenMode = 0;
    listnow = 0;
    ZeroFlags();
    flag12 = 0;
  }
}

void TimerAndStopwatchMenu()
{
  if (listnow < 0) {listnow = 0;}
  if (listnow > 2) {listnow = 2;}
  if (listnow == 2) {exitflag = 1;} else {exitflag = 0;}
  if (flag14 == 0)
  {
    repairColor = 0x24BAC0;
    tft.fillScreen(0x24BAC0);
    drawBoards();
    flag14 = 1;
  }
  if (!flag1) {
    drawSelector();
    drawString(135, 13, "T/S", BLACK, BACKGROUND_COLOR);
    drawString(13, 13, "Timer", BLACK, BACKGROUND_COLOR);
    drawString(13, 24, "Stopwatch", BLACK, BACKGROUND_COLOR);
    drawString(13, 112, "Exit", BLACK, BACKGROUND_COLOR);
    flag1 = 1;
  }
  if (listBefore != listnow)
  {
    listBefore = listnow;
    flag1 = 0;
  }
  if (millis() - lastpresstimer1 > 500) {
    if (pressnow == 3) {
    lastpresstimer1 = millis();
    if (listnow == 0) {
      selectorfunc = 22;
      ZeroFlags();
      clearArrLen();
    }
    if (listnow == 1) {
      selectorfunc = 23;
      ZeroFlags();
      clearArrLen();
    }
    }
  }
  if (exitflag == 1 && pressnow == 3)
  {
    exitFunc();
  }
}
uint32_t maxHostsInNetwork() {
  uint8_t cidr = WiFi.subnetCIDR();

  if (cidr >= 31) return 0;

  return (1ULL << (32 - cidr)) - 2;
}
String OPS_path = "";
String getcustomdoc() {
  String html = "";
    File file = SD.open(OPS_path);
  while(file.available()) {
    html += file.readString();
  }
  file.close();
  return html;
}
void OnepageHandler() {
  OPWD.send(200, "text/html;charset=utf-8", getcustomdoc());
}
static bool OPS_FLAG = 0;
void Wififunc()
{
  opros();
      if (listnow < 0) {listnow = 0;}
    if (listnow > 4) {listnow = 4;}
    if (listnow == 4) {exitflag = 1;} else {exitflag = 0;}
  if (!flag1) {
    flag1 = !flag1;
    lengthOfString[0] = 12;
    lengthOfString[1] = 14;
    lengthOfString[2] = 15;
    lengthOfString[3] = 7;
    repairColor = tft.color24to16(0x4CC9F0);
    if ((WiFi.status() != WL_CONNECTED)) {
      Dialog_message("No connection", "Go to the Settings -> WiFi tab to connect to a Wi-Fi network.", 0);
      exitFunc();
      return;
    }
  }
    if (!flag2) {
      tft.fillScreen(tft.color24to16(0x4CC9F0));
      drawBoards(tft.color24to16(0x7209B7), TFT_BLACK);
      flag2 = !flag2;
    }
    if (!flag3) {
      flag3 = !flag3;
      drawSelector();
      drawString(13, 13, "Pinger Pinky", tft.color24to16(0x4CC9F0), tft.color24to16(0x7209B7));
      drawString(100, 13, "WiFi funcs", tft.color24to16(0x7209B7), 0xFFFF);
      drawString(13, 24, "HTTP Requester", tft.color24to16(0x4CC9F0), tft.color24to16(0x7209B7));
      drawString(13, 35, "One-Page WebDoc", tft.color24to16(0x4CC9F0), tft.color24to16(0x7209B7));
      drawString(13, 46, "ScanLAN", tft.color24to16(0x4CC9F0), tft.color24to16(0x7209B7));
      drawString(13, 112, "exit", tft.color24to16(0x4CC9F0), tft.color24to16(0x7209B7));
    }
    if (listBefore != listnow) {
    listBefore = listnow;
    flag3 = 0;
    }
  if (millis() - lastpresstimer1 > 500) {
    lastpresstimer1 = millis();
    if (pressnow == 3) {
      if (listnow == 0) {
        exitrequest = 0;
        listnow = 0;
        while (!exitrequest) {
          opros();
          if (listnow < 0) {listnow = 0;}
          if (listnow > 3) {listnow = 0;}
          if (listnow == 3) {exitflag = 1;} else {exitflag = 0;}
          static int avgTime = 0;
          static int minTime = 100000;
          static int maxTime = 0;
          static int LostPack = 0;
          static int PacketLoss = 0;
          static String hostOrIP = "";
          static int NumOfPack = 3;
          static String visableHostOrIP = "";
          static int countOfSuccess = 0;
          if (!flag6) {
            if (hostOrIP.length() > 18) {
              visableHostOrIP = hostOrIP.substring(0, 18);
            } else {
              visableHostOrIP = hostOrIP;
            }
            if (NumOfPack > 255) {
              NumOfPack = 255;
            } else if (NumOfPack < 1) {
              NumOfPack = 1;
            }
          }
          if (!flag4) {
            tft.fillScreen(tft.color24to16(0xffafcc)); //розовый
            //tft.color24to16(0x023e8a); кобальт (синий)
            tft.fillRectVGradient(2, 2, TFT_HEIGHT - 4, 13, tft.color24to16(0x0b0f2a), tft.color24to16(0xff00ab));
            tft.drawCentreString("Pinger Pinky", 80, 4, 1);
            flag7 = 1;
            flag4 = !flag4;
          }
          if (!flag5) {
            drawString(13, 18, "Host/ip", TFT_BLACK);
            drawString(13, 29, "Number of packages", TFT_BLACK);
            tft.fillRect(59, 18, 97, 11, (listnow == 0) ? TFT_GREEN : TFT_LIGHTGREY);
            tft.drawRect(59, 18, 97, 11, TFT_BLACK);
            drawString(61, 20, visableHostOrIP, tft.color24to16(0x023e8a));
            tft.fillRect(122, 29, 21, 11, (listnow == 1) ? TFT_GREEN : TFT_LIGHTGREY);
            tft.drawRect(122, 29, 21, 11, TFT_BLACK);
            drawString(124, 31, String(NumOfPack), tft.color24to16(0x023e8a));
            tft.fillRect(11, 40, 27, 11, (listnow == 2) ? TFT_GREEN : TFT_LIGHTGREY);
            drawString(13, 42, "Ping", tft.color24to16(0x023e8a));
            drawString(13, 112, "Exit", (listnow == 3) ? TFT_GREEN : BACKGROUND_COLOR);
            flag5 = !flag5;
          }
          if (!flag7) {
            drawString(13, 50, "Results of pinging:", TFT_BLACK, tft.color24to16(0xffafcc));
            drawString(13, 61, "min " + String(minTime) + " / avg " + String(avgTime) + " / max " + String(maxTime), TFT_BLACK, tft.color24to16(0xffafcc));
            drawString(13, 72, "Was delivered: " + String(countOfSuccess) + "/" + String(NumOfPack), TFT_BLACK, tft.color24to16(0xffafcc));
            drawString(13, 83, "Packet loss: " + String(PacketLoss) + "%", TFT_BLACK, tft.color24to16(0xffafcc));
            flag7 = 1;
          }
          if (listnow != listBefore) {
            listBefore = listnow;
            flag5 = 0;
          }
          if (millis() - lastpresstimer1 > 500) {
            lastpresstimer1 = millis();
            if (pressnow == 3) {
              if (listnow == 0) {
                keyboardActive = 1;
                hostOrIP = keyboard("www.google.com/1.2.3.4", hostOrIP);
                flag6 = 0;
                flag5 = 0;
                flag4 = 0;
              }
              if (listnow == 1) {
                keyboardActive = 1;
                NumOfPack = keyboard("default: 3").toInt();
                flag6 = 0;
                flag5 = 0;
                flag4 = 0;
              }
              if (listnow == 2) {
                avgTime = 0;
                minTime = 100000;
                maxTime = 0;
                LostPack = 0;
                PacketLoss = 0;
                countOfSuccess = 0;
                if (hostOrIP != "") {
                  int count = 0;
                  bool isIP = 1;
                  for (int i = 0; i < hostOrIP.length(); i++) {
                    if (hostOrIP[i] == '.') {count++;}
                    if (!isdigit(hostOrIP[i]) && hostOrIP[i] != '.') {isIP = 0; break;}
                    if (hostOrIP[i] == '.' && count == 2) {hostOrIP[i] = '*';}
                  }
                  if (count != 3 && isIP == 1) {
                    Dialog_message("error", "Incorrect IP address format", 0);
                    exitrequest = 1;
                avgTime = 0;
                minTime = 100000;
                maxTime = 0;
                LostPack = 0;
                PacketLoss = 0;
                countOfSuccess = 0;
                hostOrIP = "";
                NumOfPack = 3;
                visableHostOrIP = "";
                  }
                  if (isIP) {
                    int oct1 = 0;
                    int oct2 = 0;
                    int oct3 = 0;
                    int oct4 = 0;
                    // 123.123*123.123
                    oct1 = hostOrIP.substring(0, hostOrIP.indexOf('.')).toInt();
                    oct2 = hostOrIP.substring(hostOrIP.indexOf('.') + 1, hostOrIP.indexOf('*')).toInt();
                    oct3 = hostOrIP.substring(hostOrIP.indexOf('*') + 1, hostOrIP.lastIndexOf('.')).toInt();
                    oct4 = hostOrIP.substring(hostOrIP.lastIndexOf('.') + 1).toInt();
                    for(int x : {oct1, oct2, oct3, oct4}) {
                      if (x > 255 || x < 0) {
                        Dialog_message("error", "Incorrect IP address octet(s) value", 0);
                        exitrequest = 1;
                                        avgTime = 0;
                minTime = 100000;
                maxTime = 0;
                LostPack = 0;
                PacketLoss = 0;
                hostOrIP = "";
                NumOfPack = 3;
                countOfSuccess = 0;
                visableHostOrIP = "";
                      }
                    }
                    bool accessibility[NumOfPack] = {};
                    int times[NumOfPack] = {};
                    IPAddress ip(oct1, oct2, oct3, oct4);
                    for(int i = 0; i < NumOfPack; i++) {
                      bool Result = Ping.ping(ip, 1);
                      int time = (int)Ping.averageTime();
                      accessibility[i] = Result;
                      if (Result == 1) {
                        countOfSuccess++;
                        times[i] = time;
                      }
                    }
                    int sumOfTimes = 0;
                    for (int x : times) {
                      if (x != 0) {
                      sumOfTimes += x;
                      minTime = min(x, minTime);
                      maxTime = max(x, maxTime);
                      }
                    }
                    if (countOfSuccess != 0) {
                    avgTime = sumOfTimes / countOfSuccess;
                    } else {
                      avgTime = 0;
                    }
                    LostPack = NumOfPack - countOfSuccess;
                    PacketLoss = 100 - (((float)countOfSuccess / (float)NumOfPack) * 100);
                    flag7 = 0;
                  } else {
                    bool accessibility[NumOfPack] = {};
                    int times[NumOfPack] = {};
                    for(int i = 0; i < NumOfPack; i++) {
                      bool Result = Ping.ping(hostOrIP.c_str(), 1);
                      int time = (int)Ping.averageTime();
                      accessibility[i] = Result;
                      if (Result == 1) {
                        countOfSuccess++;
                        times[i] = time;
                      }
                    }
                    int sumOfTimes = 0;
                    for (int x : times) {
                      if (x != 0) {
                      sumOfTimes += x;
                      minTime = min(x, minTime);
                      maxTime = max(x, maxTime);
                    }
                  }
                  if (countOfSuccess != 0) {
                    avgTime = sumOfTimes / countOfSuccess;
                  } else {
                    avgTime = 0;
                  }
                    LostPack = NumOfPack - countOfSuccess;
                    PacketLoss = 100 - (((float)countOfSuccess / (float)NumOfPack) * 100);
                    flag7 = 0;
                  }
                }
              }
              if (listnow == 3) {
                exitrequest = 1;
                avgTime = 0;
                minTime = 100000;
                maxTime = 0;
                LostPack = 0;
                PacketLoss = 0;
                hostOrIP = "";
                countOfSuccess = 0;
                NumOfPack = 3;
                visableHostOrIP = "";
              }
            }
          }
        }
      }
      if (listnow == 1) {

      }
      if (listnow == 2) {
        ZeroFlags();
        String filename = "";
        listnow = 0;
        exitrequest = 0;
        while (!exitrequest) {
          opros();
          if (listnow < 0) {listnow = 0;}
          if (listnow > 2) {listnow = 2;}
          if (listnow == 2) {exitflag = 1;} else {exitflag = 0;}
          if (!flag30) {
            String path = selectFileWithExtension(".html", "Select html doc");
        File file = SD.open(path, FILE_READ);
        filename = String(file.name());
        Serial.println("filename: " + filename);
        OPS_path = path;
        Serial.println("OPS_path: " + OPS_path);
        file.close();
        flag30 = 1;
          }
        if (!flag10) {
          tft.fillScreen(tft.color24to16(0x7027FF)); //фиолетовый
          tft.fillRoundRect(3, 3, 154, 13, 5, tft.color24to16(0xD8FF00)); //лаймовый
          drawString(10, 5, "One-page WebDoc", tft.color24to16(0x7027FF));
          flag10 = 1;
        }
        if (!flag11) {
          if (!OPS_FLAG) {
            tft.fillRect(13, 20, 75, 11, tft.color24to16(0x7027FF));
            drawString(13, 20, "Start server", tft.color24to16(0xD8FF00), (listnow == 0) ? TFT_RED : tft.color24to16(0x7027FF));
          } else {
            tft.fillRect(13, 20, 75, 11, tft.color24to16(0x7027FF));
            drawString(13, 20, "Stop server", tft.color24to16(0xD8FF00), (listnow == 0) ? TFT_RED : tft.color24to16(0x7027FF));
          }
          drawString(13, 31, "Select another file", tft.color24to16(0xD8FF00), (listnow == 1) ? TFT_RED : tft.color24to16(0x7027FF));
          drawString(13, 42, "Selected WebDoc:", tft.color24to16(0xD8FF00), tft.color24to16(0x7027FF));
          drawString(13, 53, filename, tft.color24to16(0xD8FF00), tft.color24to16(0x7027FF));
          drawString(13, 112, "Exit", tft.color24to16(0xD8FF00), (listnow == 2) ? TFT_RED : tft.color24to16(0x7027FF));
          flag11 = 1;
        }
        if (listBefore != listnow) {
          listBefore = listnow;
          flag11 = 0;
        }
        if (millis() - lastpresstimer1 > 500) {
          lastpresstimer1 = millis();
          if (pressnow == 3) {
            if (listnow == 0) {
              if (!OPS_FLAG) {
              Serial.println("OPS FLAG 0 (begin)");
              server.stop();
              OPWD.on("/", OnepageHandler);
              OPWD.begin();
              OPS_FLAG = 1;
              } else {
                Serial.println("OPS FLAG 1 (close)");
                OPWD.stop();
                startSDServer();
                OPS_FLAG = 0;
              }
            }
            if (listnow == 1) {
              if (OPS_FLAG == 0) {
              flag30 = 0;
              flag11 = 0;
              }
            }
            if (listnow == 2) {
              exitrequest = 1;
              ZeroFlags();
              startSDServer();
            }
          }
        }
      }
      }
      if (listnow == 3) {
        exitrequest = 0;
        listnow = 0;
        while (!exitrequest) {
          opros();
          //tft.color24to16(0x00f5D4) неоновая мята
          //tft.color24to16(0x365447) ноново розовый
          //tft.color24to16(0x171717) тёмно серый
          if (listnow < 0) {listnow = 0;}
          if (listnow > 1) {listnow = 1;}
          if (listnow == 1) {exitflag = 1;} else {exitflag = 0;}
          if (!flag5) {
            tft.fillScreen(tft.color24to16(0x00f5D4));
            tft.fillRectVGradient(3, 3, 154, 11, tft.color24to16(0x00f5D4), tft.color24to16(0x365447));
            tft.setTextColor(tft.color24to16(0x171717));
            tft.drawCentreString("ScanLAN", 80, 5, 1);
            flag5 = 1;
          }
          if (!flag6) {
            flag6 = 1;
            drawString(8, 15, "GatewayIP:" + WiFi.gatewayIP().toString(), tft.color24to16(0x365447), tft.color24to16(0x00f5D4));
            drawString(8, 26, "SubNetMask:" + WiFi.subnetMask().toString(), tft.color24to16(0x365447), tft.color24to16(0x00f5D4));
            drawString(8, 37, "Max hosts: " + String(maxHostsInNetwork()), tft.color24to16(0x365447), tft.color24to16(0x00f5D4));
          }
          if (!flag7) {
            flag7 = 1;
            drawString(8, 48, "Start scanning", tft.color24to16(0x171717), (listnow == 0) ? tft.color24to16(0x365447) : tft.color24to16(0x00f5D4));
            drawString(8, 112, "Exit", tft.color24to16(0x171717), (listnow == 1) ? tft.color24to16(0x365447) : tft.color24to16(0x00f5D4));
          }
          if (listBefore != listnow) {
            listBefore = listnow;
            flag7 = 0;
          }
          if (millis() - lastpresstimer1 > 500) {
            if (pressnow == 3) {
              if (listnow == 0) {
                static std::vector<IPAddress> hosts;
                hosts.clear();
                IPAddress network = WiFi.networkID();
                uint32_t baseIP = ((uint32_t)network[0] << 24) | ((uint32_t)network[1] << 16) | ((uint32_t)network[2] << 8) | ((uint32_t)network[3]);
                uint32_t maxHosts = maxHostsInNetwork();
                tft.fillScreen(tft.color24to16(0x365447));
                for (uint32_t i = 1; i <= maxHosts; i++) {
                  opros();
                  uint32_t rawIP = baseIP + i;
                  IPAddress targetIP((rawIP >> 24) & 0xFF, (rawIP >> 16) & 0xFF, (rawIP >> 8) & 0xFF, rawIP & 0xFF);
                  drawString(13, 17, "Progress: " + String(i) + "/" + String(maxHosts), TFT_BLACK, tft.color24to16(0x00f5D4));
                  if (Ping.ping(targetIP, 1)) {
                    hosts.push_back(targetIP);
                    drawString(13, 28, "Hosts found: " + String(hosts.size()), TFT_BLACK, tft.color24to16(0x00f5D4));
                    }
                  yield();
                  }
                while (!exitrequest) {
                  {
                    bool listExit = false;
                    int selectedHost = 0;
                    int page = -1;
                    flag8 = 0;
                    flag9 = 0;
                    const uint16_t bg = tft.color24to16(0xf0442e);
                    const uint16_t fg = tft.color24to16(0x171717);
                    const uint16_t selectedBg = tft.color24to16(0xf5f0dc);
                    while (!listExit && !exitrequest)
                    {
                      opros();
                      if (millis() - lastpresstimer1 > 200)
                      {
                        bool moved = false;
                        if (pressnow == 1 && selectedHost > 0)
                        {
                          selectedHost--;
                          moved = true;
                        }
                        else if (pressnow == 5 && !hosts.empty() && selectedHost < (int)hosts.size() - 1)
                        {
                          selectedHost++;
                          moved = true;
                        }
                        else if (pressnow == 2)
                        {
                          listExit = true;
                          exitrequest = 1;
                        }
                        if (moved)
                        {
                          lastpresstimer1 = millis();
                        }
                      }
                      int currentPage = selectedHost / 8;
                      if (!flag8 || page != currentPage)
                      {
                        flag8 = 1;
                        flag9 = 0;
                        page = currentPage;
                        tft.fillScreen(bg);
                        tft.drawCentreString("ScanLAN: " + String(hosts.size()), 80, 1, 1);
                        for (int row = 0; row < 8; row++)
                        {
                          tft.drawRect(3, 17 + row * 13, TFT_WIDTH - 6, 13, fg);
                        }
                        if (hosts.empty())
                        {
                          drawString(8, 48, "No hosts found", fg, bg);
                        }
                        else
                        {
                          int start = page * 8;
                          int end = min(start + 8, (int)hosts.size());
                          for (int i = start; i < end; i++)
                          {
                            int row = i - start;
                            int y = 19 + row * 13;
                            uint16_t textBg = (i == selectedHost) ? selectedBg : bg;
                            uint16_t textFg = (i == selectedHost) ? fg : TFT_BLACK;
                            tft.fillRect(5, 18 + row * 13, TFT_WIDTH - 10, 11, textBg);
                            drawString(8, y, hosts[i].toString(), textFg, textBg);
                          }
                        }
                        String pageInfo =
                            String(page + 1) + "/" +
                            String(max(1, (int)((hosts.size() + 7) / 8)));
                        tft.drawRightString(
                            pageInfo, TFT_WIDTH - 4, 119, 1);
                        flag9 = 1;
                      }
                      yield();
                    }
                    ZeroFlags();
                  }
                }
              }
            }
          }
        }
      }
    }
  }
  if (exitflag == 1 && pressnow == 3) {
        exitFunc();
        clearArrLen();
    }
  }
void nrf24l01func()
{
  if (diag_flag3 == 0)
  {
    bool found = false;
    if (radio.begin(&nrf24l01_spi))
    {
      found = true;
    }
    else
    {
      for (int i = 0; i < 5; i++)
      {
        nrf24l01_spi.begin(14, 12, 13, 15);
        if (radio.begin(&nrf24l01_spi))
        {
          found = true;
          break;
        }
      }
    }
    if (!found)
    {
      Dialog_message("Error", "NRF24L01 not found", 0);
      exitFunc();
      return;
    }
    Dialog_message("Notification", "NRF24L01 found", 0);
    diag_flag3 = 1;
  }

  if (listnow < 0)
    listnow = 0;
  if (listnow > 4)
    listnow = 4;
  if (listnow == 4)
    exitflag = 1;
  else
    exitflag = 0;
  if (flag23 == 0)
    tft.fillScreen(TFT_PINK);
  flag23 = 1;
  if (flag15 == 0)
  {
    lengthOfString[0] = 19;
    lengthOfString[1] = 12;
    lengthOfString[2] = 22;
    lengthOfString[3] = 9;
    drawBoards();
    drawSelector();
    drawString(135, 13, "nrfFunc", BLACK, BACKGROUND_COLOR);
    drawString(13, 13, "listening to the BC", BLACK, BACKGROUND_COLOR);
    drawString(13, 24, "Broadcasting", BLACK, BACKGROUND_COLOR);
    drawString(13, 35, "Rec. the BC on SD-card", BLACK, BACKGROUND_COLOR);
    drawString(13, 46, "KILLRADIO", BLACK, BACKGROUND_COLOR);
    drawString(13, 112, "Exit", BLACK, BACKGROUND_COLOR);
    flag15 = 1;
  }
  if (listBefore != listnow)
  {
    listBefore = listnow;
    flag15 = 0;
  }
  if (millis() - lastpresstimer1 > 1000)
  {
    lastpresstimer1 = millis();
    if (pressnow == 3 && flagpress == 0)
    {
      if (listnow == 3 && radio.begin(&nrf24l01_spi))
      {
        clearArrLen();
        listnow = 0;
        selectorfunc = 16;
      }
    }
  }
  if (exitflag == 1 && pressnow == 3)
  {
    clearArrLen();
    ZeroFlags();
    listnow = 0;
    exitFunc();
  }
}
void KILLRADIO()
{
  if (listnow < 0)
    listnow = 0;
  if (listnow > 3)
    listnow = 3;
  if (listnow == 3)
    exitflag = 1;
  else
  {
    exitflag = 0;
  }
  radio.begin(&nrf24l01_spi);
  radio.powerDown();
  radio.powerUp();
  radio.setPALevel(RF24_PA_MAX);
  lengthOfString[0] = 21;
  lengthOfString[1] = 12;
  lengthOfString[2] = 6;
  if (flag21 == 0)
  {
    tft.fillScreen(TFT_RED);
    drawBoards();
    drawSelector();
    drawString(100, 13, "Killing radio", BLACK, BACKGROUND_COLOR);
    drawString(13, 13, "Set speed of spamming", BLACK, BACKGROUND_COLOR);
    drawString(13, 24, "Set channels", BLACK, BACKGROUND_COLOR);
    drawString(13, 35, "Attack", BLACK, BACKGROUND_COLOR);
    drawString(13, 112, "Exit", BLACK, BACKGROUND_COLOR);
    flag21 = 1;
  }
  if (listBefore != listnow)
  {
    listBefore = listnow;
    flag21 = 0;
  }
  if (millis() - lastpresstimer1 > 1000)
  {
    if (pressnow == 3 && flagpress == 0)
    {
      flagpress = 1;
      lastpress = millis();
      if (listnow == 0)
      {
        listnow = 0;
        clearArrLen();
        selectorfunc = 17;
      }
      if (listnow == 1)
      {
        listnow = 0;
        clearArrLen();
        selectorfunc = 18;
      }
      if (listnow == 2)
      {
        listnow = 0;
        clearArrLen();
        selectorfunc = 19;
        radio.setAutoAck(false);
        radio.setPALevel(RF24_PA_MAX);
        if (radio.isChipConnected() == 0)
        {
          if (radio.begin(&nrf24l01_spi) == 0)
          {
            Dialog_message("Error", "NRF24L01 not found", 0);
            selectorfunc = 0;
            return;
          }
        }
        Dialog_message("Notification", "This tool is capable of interfering with the operation of WI-FI, BL, and NRF networks. Use it wisely.", 0);
      }
    }
  }
  if (exitflag == 1 && pressnow == 3 && flagpress == 0)
  {
    exitFunc();
  }
}
void setChannelsToAttack()
{
  if (listnow < 0)
    listnow = 0;
  if (listnow > 1)
    listnow = 1;
  if (listnow == 1)
    exitflag = 1;
  else
    exitflag = 0;
  lengthOfString[0] = 13;
  if (flag24 == 0)
  {
    tft.fillScreen(TFT_OLIVE);
    flag24 = 1;
  }
  if (flag25 == 0)
  {
    drawBoards();
    tft.fillRect(70, 24, 70, 20, TFT_OLIVE);
    drawSelector();
    drawString(90, 13, "SetChannels", BLACK, BACKGROUND_COLOR);
    drawString(13, 13, "Sel. chan.:", BLACK, BACKGROUND_COLOR);
    tft.fillRect(13, 24, 100, 20, TFT_OLIVE);
    drawString(13, 24, channels[selectedchannels], BLACK);
    drawString(13, 112, "Exit", BLACK, BACKGROUND_COLOR);
    flag25 = 1;
  }
  if (listBefore != listnow)
  {
    listBefore = listnow;
    flag25 = 0;
  }
  if (millis() - lastpresstimer1 > 1000)
  {
    lastpresstimer1 = millis();
    if (pressnow == 2 && flagpress == 0 && selectedchannels > 0)
    {
      selectedchannels--;
      flag25 = 0;
    }
    else if (pressnow == 4 && flagpress == 0 && selectedchannels < 3)
    {
      selectedchannels++;
      flag25 = 0;
    }
  }
  if (exitflag == 1 && pressnow == 3 && flagpress == 0)
  {
    ZeroFlags();
    clearArrLen();
    selectorfunc = 16;
  }
}
String generateRandomString(int length)
{
  String chars = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
  String result = "";
  for (int i = 0; i < length; i++)
  {
    result += chars[random(chars.length())];
  }
  return result;
}
void setSpeedofSpamming()
{
  if (listnow < 0)
    listnow = 0;
  if (listnow > 1)
    listnow = 1;
  if (listnow == 1)
    exitflag = 1;
  else
    exitflag = 0;
  lengthOfString[0] = 10;
  if (flag22 == 0)
  {
    tft.fillScreen(TFT_DARKCYAN);
    drawBoards();
    drawSelector();
    drawString(90, 13, "setSpeed", BLACK, BACKGROUND_COLOR);
    drawString(13, 13, "Sel. speed:", BLACK, BACKGROUND_COLOR);
    tft.fillRect(13, 24, 100, 20, TFT_DARKCYAN);
    drawString(13, 24, nrfSpeedsStr[nrfselectedspeed], BLACK);
    drawString(13, 112, "Exit", BLACK, BACKGROUND_COLOR);
    flag22 = 1;
  }
  if (listBefore != listnow)
  {
    listBefore = listnow;
    flag22 = 0;
  }
  if (millis() - lastpresstimer1 > 1000)
  {
    lastpresstimer1 = millis();
    if (pressnow == 4 && flagpress == 0 && nrfselectedspeed < 2)
    {
      nrfselectedspeed++;
      radio.setDataRate(nrfSpeeds[nrfselectedspeed]);
      flag22 = 0;
    }
    else if (pressnow == 2 && flagpress == 0 && nrfselectedspeed > 0)
    {
      nrfselectedspeed--;
      radio.setDataRate(nrfSpeeds[nrfselectedspeed]);
      flag22 = 0;
    }
  }
  if (exitflag == 1 && pressnow == 3 && flagpress == 0)
  {
    selectorfunc = 16;
    ZeroFlags();
    listnow = 0;
    clearArrLen();
  }
}
String textAnimation(String text, int len)
{
  String result = "";
  uint8_t currentUpperCharIndex = textanimcount;
  for (int i = 0; i < len; i++)
  {
    if (i == currentUpperCharIndex)
    {
      result += (char)toupper(text[i]);
    }
    else
    {
      result += (char)text[i];
    }
  }
  return result;
}
void attackNRF()
{
  static uint32_t attacktimer;
  static uint8_t chSEL = 0;

  if (listnow < 6)
    listnow = 6;
  if (listnow > 7)
    listnow = 7;
  if (listnow == 7)
    exitflag = 1;
  else
    exitflag = 0;

  if (flag26 == 0)
  {
    lengthOfString[6] = 12;
    tft.fillScreen(TFT_DARKGREY);
    drawBoards();
    drawSelector();
    drawString(13, 13, "Spamming NRF24L01", BLACK, BACKGROUND_COLOR);
    drawString(13, 24, "Channel: ", BLACK, BACKGROUND_COLOR);
    drawString(13, 35, "Data rate: " + String(nrfSpeedsStr[nrfselectedspeed]), BLACK, BACKGROUND_COLOR);
    drawString(13, 79, "Pause/attack", BLACK, BACKGROUND_COLOR);
    drawString(13, 112, "Exit", BLACK, BACKGROUND_COLOR);

    if (selectedchannels == 0)
      chSEL = 1;
    else if (selectedchannels == 1)
      chSEL = 2;
    else if (selectedchannels == 2)
      chSEL = 3;
    else if (selectedchannels == 3)
      chSEL = 10;

    flag26 = 1;
  }

  if (millis() - attacktimer >= 2)
  {
    attacktimer = millis();

    if (millis() - textdelay > 200)
    {
      textdelay = millis();
      tft.setTextSize(2);
      drawString(35, 46, textAnimation("attack", 6), BLACK, BACKGROUND_COLOR);
      tft.setTextSize(1);
      if (textanimcount == 7)
        textanimcount = 0;
      else
        textanimcount++;
    }

    if (attackSTOP == 0)
    {
      for (int i = 0; i < 125; i += chSEL)
      {
        drawString(55, 24, String(i), BLACK, BACKGROUND_COLOR);
        garbageStringForAttack = generateRandomString(32);
        radio.setChannel(i);
        radio.writeFast(garbageStringForAttack.c_str(), 32);
      }
    }

    if (listBefore != listnow)
    {
      listBefore = listnow;
      flag26 = 0;
    }

    if (millis() - lastpresstimer1 > 1000)
    {
      lastpresstimer1 = millis();
      if (pressnow == 3 && flagpress == 0 && listnow == 6)
      {
        flagpress = 1;
        attackSTOP = !attackSTOP;
        if (attackSTOP == 1)
        {
          tft.fillCircle(140, 60, 5, TFT_RED);
        }
        else
        {
          tft.fillCircle(140, 60, 5, TFT_DARKGREY);
        }
      }
    }
  }
  if (exitflag == 1 && pressnow == 3 && flagpress == 0)
  {
    flagpress = 1;
    attackSTOP = 0;
    listnow = 0;
    clearArrLen();
    exitFunc();
  }
}
void Settings()
{
  if (listnow < 0)
    listnow = 0;
  if (listnow > 6)
    listnow = 6;
  if (listnow == 6)
    exitflag = 1;
  else
    exitflag = 0;
  if (flag6 == 0)
  {
    tft.fillScreen(0x4D27);
    flag6 = 1;
  }
  if (flag11 == 0)
  {
    drawBoards();
    lengthOfString[0] = 9;
    lengthOfString[1] = 10;
    lengthOfString[2] = 17;
    lengthOfString[3] = 9;
    lengthOfString[4] = 11;
    lengthOfString[5] = 18;
    drawSelector();
    drawString(13, 13, "Time&date", BLACK, BACKGROUND_COLOR);
    drawString(95, 13, "Settings", BLACK, BACKGROUND_COLOR);
    drawString(13, 24, "Wi-Fi mode", BLACK, BACKGROUND_COLOR);
    drawString(13, 35, "Battery and sleep", BLACK, BACKGROUND_COLOR);
    drawString(13, 46, "changeUI", BLACK, BACKGROUND_COLOR);
    drawString(13, 57, "Diagnostics", BLACK, BACKGROUND_COLOR);
    drawString(13, 68, "Calibrate keyboard", BLACK, BACKGROUND_COLOR);
    drawString(13, 112, "Exit", BLACK, BACKGROUND_COLOR);
    drawString(55, 57, strbatteryVoltage, BLACK, BACKGROUND_COLOR);
    drawString(13, 101, ((wifimode == 1) ? WiFi.softAPIP().toString() : WiFi.localIP().toString()), BLACK, BACKGROUND_COLOR);
    flag11 = 1;
  }
  if (listBefore != listnow)
  {
    listBefore = listnow;
    flag11 = 0;
  }
  if (millis() - lastpresstimer1 > 1000)
  {
    if (pressnow == 3 && flagpress == 0)
    {
      flagpress = 1;
      lastpress = millis();
      if (listnow == 0)
      {
        listnow = 0;
        clearArrLen();
        selectorfunc = 13;
        setTimeDate();
      }
      if (listnow == 1) {
        listnow = 0;
        clearArrLen();
        selectorfunc = 21;
        WIFIsettings();
      }
      if (listnow == 2)
      {
        listnow = 0;
        clearArrLen();
        selectorfunc = 15;
        setBatterySettings();
      }
      if (listnow == 3)
      {
        clearArrLen();
        listnow = 0;
        selectorfunc = 20;
      }
      if (listnow == 4)
      {
        clearArrLen();
        Diagnostics();
        listnow = 0;
        selectorfunc = 11;
      }
      if (listnow == 5) {
        exitrequest = 0;
        uint32_t timer = millis();
        while (millis() - timer < 20000) {
          if (!flag20) {
            tft.fillRectVGradient(0, 0, 160, 128, TFT_GOLD, TFT_MAGENTA);
          tft.fillRoundRect(0, 0, TFT_HEIGHT, 11, 5, TFT_GOLD);
          tft.drawCentreString("Keyboard calibrate", 80, 2, 1);
            flag20 = !flag20;
          }
          tft.fillRect(18, 110, 100, 11, TFT_WHITE);
          drawString(20, 110, "Time to exit: " + String((20 - ((millis() - timer) / 1000))), BLACK);
          tft.setTextSize(3);
          tft.fillRect(23, 47, 74, 27, TFT_WHITE);
          drawString(25, 50, String(analogRead(pinjoystick)), TFT_BLACK);
          tft.setTextSize(1);
        }
        exitFunc();
        exitrequest = 1;
      }
    }
  }
  if (exitflag == 1 && pressnow == 3)
  {
    exitFunc();
  }
}
void changeUI()
{
  static int selectedUI;
  static const String titleUI[2]{"basedDEUI", "ksenoDEUI"};
  if (listnow < 0)
    listnow = 0;
  if (listnow > 1)
    listnow = 1;
  if (listnow == 1)
    exitflag = 1;
  else
    exitflag = 0;
  lengthOfString[0] = 16;
  if (flag24 == 0)
  {
    tft.fillScreen(TFT_GOLD);
    flag24 = 1;
  }
  DEUI = selectedUI;
  if (flag20 == 0)
  {
    drawBoards();
    tft.fillRect(70, 24, 70, 20, TFT_GOLD);
    drawSelector();
    drawString(116, 13, "SetUI", BLACK, BACKGROUND_COLOR);
    drawString(13, 13, "Sel. Desktop UI:", BLACK, BACKGROUND_COLOR);
    tft.fillRect(13, 24, 100, 20, TFT_GOLD);
    drawString(13, 24, titleUI[selectedUI], BLACK);
    drawString(13, 112, "Exit", BLACK, BACKGROUND_COLOR);
    flag20 = 1;
  }
  if (listBefore != listnow)
  {
    listBefore = listnow;
    flag20 = 0;
  }
  if (millis() - lastpresstimer1 > 1000)
  {
    lastpresstimer1 = millis();
    if (pressnow == 2 && flagpress == 0 && selectedUI > 0)
    {
      selectedUI--;
      flag20 = 0;
    }
    else if (pressnow == 4 && flagpress == 0 && selectedUI < 1)
    {
      selectedUI++;
      flag20 = 0;
    }
  }
  if (exitflag == 1 && pressnow == 3)
  {
    ZeroFlags();
    clearArrLen();
    tft.flush();
    eepromseve();
    selectorfunc = 0;
  }
}
void setBatterySettings()
{
  if (listnow < 4)
    listnow = 4;
  if (listnow > 7)
    listnow = 7;
  if (listnow == 7)
    exitflag = 1;
  else
    exitflag = 0;
  if (flag1 == 0)
  {
    tft.fillScreen(TFT_BLUE);
    flag1 = 1;
  }
  if (flag20 == 0)
  {
    lengthOfString[4] = 10;
    lengthOfString[5] = 10;
    lengthOfString[6] = 10;
    drawBoards();
    drawSelector();
    drawString(50, 13, "Battery settings", BLACK, BACKGROUND_COLOR);
    drawString(8, 24, "battery voltage equation", BLACK);
    drawString(10, 35, "V(b)=(AnalogS/4095)*3.3", TFT_GOLD);
    drawString(10, 46, "*(((R1+R2)/R2)+k)", TFT_GOLD);
    drawString(13, 57, "R1 = " + String(R1), BLACK, BACKGROUND_COLOR);
    drawString(13, 68, "R2 = " + String(R2), BLACK, BACKGROUND_COLOR);
    drawString(13, 79, "k = " + String(k, 4), BLACK, BACKGROUND_COLOR);
    drawString(13, 112, "Exit", BLACK, BACKGROUND_COLOR);
    flag20 = 1;
  }
  if (listBefore != listnow)
  {
    listBefore = listnow;
    flag20 = 0;
  }
  if (millis() - lastpresstimer1 > 200)
  {
    lastpresstimer1 = millis();
    if (listnow == 4)
    {
      if (pressnow == 4)
      {
        flag20 = 0;
        R1 += 100;
      }
      else if (pressnow == 2)
      {
        flag20 = 0;
        R1 -= 100;
      }
    }
    if (listnow == 5)
    {
      if (pressnow == 4)
      {
        R2 += 100;
        flag20 = 0;
      }
      else if (pressnow == 2)
      {
        R2 -= 100;
        flag20 = 0;
      }
    }
    if (listnow == 6)
    {
      if (pressnow == 4)
      {
        k += 0.0005;
        flag20 = 0;
      }
      else if (pressnow == 2)
      {
        k -= 0.0005;
        flag20 = 0;
      }
    }
  }
  if (exitflag == 1 && pressnow == 3)
  {
    listnow = 0;
    clearArrLen();
    eepromseve();
    exitFunc();
  }
}
void drawTimeDateSelector(uint8_t listnow)
{
  uint8_t width[2]{28, 27};
  if (listnow != listnow_before)
  {
    tft.fillRoundRect(68, 71 + (20 * listnow), width[listnow], 20, 5, TFT_GREEN);
    tft.fillRoundRect(68, 71 + (20 * !listnow), width[listnow_before], 20, 5, TFT_SILVER);
    listnow_before = listnow;
  }
}
void setTimeDate()
{
  if (listnow < 0)
    listnow = 0;
  if (listnow > 1)
    listnow = 1;
  if (listnow == 1)
    exitflag = 1;
  else
    exitflag = 0;
  if (firstRunsTD)
  {
    flag16 = 0;
    flag17 = 0;
    firstRunsTD = false;
  }
  if (flag17 == 0)
  {
    tft.fillScreen(TFT_SILVER);
    flag17 = 1;
  }
  if (flag16 == 0)
  {
    drawBoards();
    drawTimeDateSelector(listnow);
    drawString(95, 13, "date&time", BLACK, BACKGROUND_COLOR);
    tft.setTextFont(1);
    tft.setTextSize(2);
    drawString(30, 24, String(String(now.day()) + String("/") + String(now.month()) + String("/") + String(now.year())), BLACK);
    drawString(30, 44, formatTimeWithSeconds(now.hour(), now.minute(), now.second()), BLACK);
    tft.setTextSize(1);
    tft.setTextFont(2);
    drawString(70, 73, "SET", BLACK, BACKGROUND_COLOR);
    drawString(70, 93, "Exit", BLACK, BACKGROUND_COLOR);
    tft.setTextFont(1);
    flag16 = 1;
  }
  if (listBefore != listnow)
  {
    listBefore = listnow;
    flag16 = 0;
  }
  if (millis() - timer1 > 1000)
  {
    timer1 = millis();
    tft.setTextFont(1);
    tft.setTextSize(2);
    tft.fillRect(30, 24, 120, 45, TFT_SILVER);
    drawString(30, 24, String(String(now.day()) + String("/") + String(now.month()) + String("/") + String(now.year())), BLACK);
    drawString(30, 44, formatTimeWithSeconds(now.hour(), now.minute(), now.second()), BLACK);
    tft.setTextFont(1);
    tft.setTextSize(1);
  }
  if (millis() - lastpresstimer1 > 1000)
  {
    if (pressnow == 3 && flagpress == 0)
    {
      flagpress = 1;
      lastpress = millis();
      if (listnow == 0)
      {
        clearArrLen();
        selectorfunc = 14;
        return;
      }
    }
  }
  if (exitflag == 1 && pressnow == 3)
  {
    clearArrLen();
    exitFunc();
  }
}
int findStringIndex(String arr[], int size, String target)
{
  for (int i = 0; i < size; i++)
  {
    if (arr[i] == target)
    {
      return i;
    }
  }
  return -1;
}
int getDaysInMonth(int month, int year)
{
  switch (month)
  {
  case 2:
    if ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0))
    {
      return 29;
    }
    else
    {
      return 28;
    }
  case 4:
  case 6:
  case 9:
  case 11:
    return 30;
  default:
    return 31;
  }
}
void processSetTD()
{
  static int step = 0;
  static int Hlistnow = 0; // 0 - часы, 1 - минуты, 2 - день, 3 - месяц, 4 - год
  static int newHourIndex = 0;
  static int newMinuteIndex = 0;
  static int newDay = 0;
  static int newMonth = 0;
  static int newYear = 0;

  if (firstRunpsTD)
  {
    step = 0;
    Hlistnow = 0;
    flag17 = 0;
    flag19 = 0;
    flag20 = 0;
    flag27 = 0;
    firstRunpsTD = false;


    newDay = now.day();
    newMonth = now.month();
    newYear = now.year();
  }

  if (flag19 == 0)
  {
    currentHour = (now.hour() < 10) ? "0" + String(now.hour()) : String(now.hour());
    currentMinute = (now.minute() < 10) ? "0" + String(now.minute()) : String(now.minute());
    flag19 = 1;
  }

  indexHour = findStringIndex(hourStrings, 24, currentHour);
  indexMinute = findStringIndex(minuteStrings, 60, currentMinute);

  if (indexHour == -1)
    indexHour = 0;
  if (indexMinute == -1)
    indexMinute = 0;

  if (flag20 == 0)
  {
    newHourIndex = indexHour;
    newMinuteIndex = indexMinute;
    flag20 = 1;
  }

  if (step == 0)
  {
    if (flag17 == 0)
    {
      tft.fillScreen(TFT_DARKGREY);
      drawBoards();
      tft.setTextFont(1);
      tft.setTextSize(2);


      drawString(50, 44, hourStrings[newHourIndex], (Hlistnow == 0) ? TFT_RED : BLACK);
      drawString(80, 44, ":", BLACK);
      drawString(95, 44, minuteStrings[newMinuteIndex], (Hlistnow == 1) ? TFT_RED : BLACK);

      tft.setTextSize(1);

      int prevHour1 = (newHourIndex - 1 + 24) % 24;
      int prevHour2 = (newHourIndex - 2 + 24) % 24;
      drawString(55, 30, hourStrings[prevHour1], BLACK);
      drawString(55, 19, hourStrings[prevHour2], BLACK);
      int nextHour1 = (newHourIndex + 1) % 24;
      int nextHour2 = (newHourIndex + 2) % 24;
      drawString(55, 65, hourStrings[nextHour1], BLACK);
      drawString(55, 76, hourStrings[nextHour2], BLACK);


      int prevMin1 = (newMinuteIndex - 1 + 60) % 60;
      int prevMin2 = (newMinuteIndex - 2 + 60) % 60;
      drawString(100, 30, minuteStrings[prevMin1], BLACK);
      drawString(100, 19, minuteStrings[prevMin2], BLACK);


      int nextMin1 = (newMinuteIndex + 1) % 60;
      int nextMin2 = (newMinuteIndex + 2) % 60;
      drawString(100, 65, minuteStrings[nextMin1], BLACK);
      drawString(100, 76, minuteStrings[nextMin2], BLACK);


      tft.setTextSize(1);
      drawString(13, 100, "Use <> to switch", TFT_WHITE, BACKGROUND_COLOR);
      drawString(13, 110, "Press to confirm", TFT_GREEN, BACKGROUND_COLOR);

      flag17 = 1;
    }


    if (millis() - lastpresstimer1 > 300)
    {
      lastpresstimer1 = millis();

      if (Hlistnow == 0)
      {
        if (pressnow == 1)
        {
          newHourIndex = (newHourIndex - 1 + 24) % 24;
          flag17 = 0;
        }
        else if (pressnow == 5)
        {
          newHourIndex = (newHourIndex + 1) % 24;
          flag17 = 0;
        }
        else if (pressnow == 4)
        {
          Hlistnow = 1;
          flag17 = 0;
        }
      }
      else if (Hlistnow == 1)
      {
        if (pressnow == 1)
        {
          newMinuteIndex = (newMinuteIndex - 1 + 60) % 60;
          flag17 = 0;
        }
        else if (pressnow == 5)
        {
          newMinuteIndex = (newMinuteIndex + 1) % 60;
          flag17 = 0;
        }
        else if (pressnow == 2)
        {
          Hlistnow = 0;
          flag17 = 0;
        }
      }


      if (pressnow == 3 && flagpress == 0)
      {
        flagpress = 1;
        step = 1;
        Hlistnow = 2;
        flag27 = 0;
      }
    }
  }

  else if (step == 1)
  {
    if (flag27 == 0)
    {
      tft.fillScreen(TFT_ORANGE);
      drawBoards();
      tft.setTextSize(2);


      uint16_t dayColor = (Hlistnow == 2) ? TFT_RED : BLACK;
      uint16_t monthColor = (Hlistnow == 3) ? TFT_RED : BLACK;
      uint16_t yearColor = (Hlistnow == 4) ? TFT_RED : BLACK;


      String dayStr = (newDay < 10) ? "0" + String(newDay) : String(newDay);
      String monthStr = (newMonth < 10) ? "0" + String(newMonth) : String(newMonth);

      drawString(30, 44, dayStr, dayColor);
      drawString(55, 44, "/", BLACK);
      drawString(65, 44, monthStr, monthColor);
      drawString(90, 44, "/", BLACK);
      drawString(100, 44, String(newYear), yearColor);

      tft.setTextSize(1);


      if (Hlistnow == 2)
      {
        drawString(30, 30, String(newDay - 2), BLACK);
        drawString(30, 19, String(newDay - 1), BLACK);
        drawString(30, 65, String(newDay + 1), BLACK);
        drawString(30, 76, String(newDay + 2), BLACK);
      }
      else if (Hlistnow == 3)
      {
        drawString(65, 30, String(newMonth - 2), BLACK);
        drawString(65, 19, String(newMonth - 1), BLACK);
        drawString(65, 65, String(newMonth + 1), BLACK);
        drawString(65, 76, String(newMonth + 2), BLACK);
      }
      else if (Hlistnow == 4)
      {
        drawString(100, 30, String(newYear - 2), BLACK);
        drawString(100, 19, String(newYear - 1), BLACK);
        drawString(100, 65, String(newYear + 1), BLACK);
        drawString(100, 76, String(newYear + 2), BLACK);
      }


      drawString(13, 100, "Use <> to switch", TFT_WHITE, BACKGROUND_COLOR);
      drawString(13, 110, "Press to save", TFT_GREEN, BACKGROUND_COLOR);

      flag27 = 1;
    }


    if (millis() - lastpresstimer1 > 300)
    {
      lastpresstimer1 = millis();


      if (pressnow == 4)
      {
        if (Hlistnow < 4)
        {
          Hlistnow++;
          flag27 = 0;
        }
      }
      else if (pressnow == 2)
      {
        if (Hlistnow > 2)
        {
          Hlistnow--;
          flag27 = 0;
        }
      }

      if (Hlistnow == 2)
      {
        if (pressnow == 1)
        {
          newDay--;
          flag27 = 0;
        }
        else if (pressnow == 5)
        {
          newDay++;
          flag27 = 0;
        }
        newDay = constrain(newDay, 1, getDaysInMonth(newMonth, newYear));
      }
      else if (Hlistnow == 3)
      {
        if (pressnow == 1)
        {
          newMonth--;
          flag27 = 0;
        }
        else if (pressnow == 5)
        {
          newMonth++;
          flag27 = 0;
        }
        newMonth = constrain(newMonth, 1, 12);
        int maxDays = getDaysInMonth(newMonth, newYear);
        if (newDay > maxDays)
          newDay = maxDays;
        flag27 = 0;
      }
      else if (Hlistnow == 4)
      {
        if (pressnow == 1)
        {
          newYear--;
          flag27 = 0;
        }
        else if (pressnow == 5)
        {
          newYear++;
          flag27 = 0;
        }
        newYear = constrain(newYear, 2000, 2099);
        int maxDays = getDaysInMonth(newMonth, newYear);
        if (newDay > maxDays)
          newDay = maxDays;
        flag27 = 0;
      }

      if (pressnow == 3 && flagpress == 0)
      {
        flagpress = 1;
        update_RTC(newHourIndex, newMinuteIndex, 0, newDay, newMonth, newYear);
        firstRunpsTD = true;
        clearArrLen();
        exitFunc();
      }
    }
  }
}
void update_RTC(int hourIndex, int minuteIndex, int second, int day, int month, int year)
{
  int hour = hourIndex;
  int minute = minuteIndex;
  DateTime setTD(year, month, day, hour, minute, second);
  rtc.adjust(setTD);
  now = rtc.now();
}
void Diagnostics()
{
  if (listnow < 0)
  {
    listnow = 0;
  }
  if (listnow > 7)
  {
    listnow = 7;
  }
  if (listnow == 7)
  {
    exitflag = 1;
  }
  else
  {
    exitflag = 0;
  }
  if (!flag35) {
    tft.fillScreen(0x343C);
    flag35 = !flag35;
  }
  if (!flag18)
  {
    flag18 = !flag18;
    lengthOfString[0] = 16;
    lengthOfString[1] = 10;
    lengthOfString[2] = 7;
    lengthOfString[3] = 9;
    lengthOfString[4] = 18;
    lengthOfString[5] = 24;
    lengthOfString[6] = 10;
    drawBoards();
    drawSelector();
    drawString(13, 13, "Test all devices", BLACK, BACKGROUND_COLOR);
    drawString(110, 13, "Diag.", BLACK, BACKGROUND_COLOR);
    drawString(13, 24, "Test Radio", BLACK, BACKGROUND_COLOR);
    drawString(13, 35, "Test IR", BLACK, BACKGROUND_COLOR);
    drawString(13, 46, "Test RFID", BLACK, BACKGROUND_COLOR);
    drawString(13, 57, "Test SD-card speed", BLACK, BACKGROUND_COLOR);
    drawString(13, 68, "Test Wi-Fi", BLACK, BACKGROUND_COLOR);
    drawString(13, 79, "ESP32 info", BLACK, BACKGROUND_COLOR);
    drawString(13, 90, "Last reset reason: ", BLACK, BACKGROUND_COLOR);
    drawString(13, 101, String((esp_reset_reason() == 0) ? "UNKNOWN" :
                               (esp_reset_reason() == 1) ? "POWER-ON-EVENT" :
                               (esp_reset_reason() == 2) ? "EXTERNAL PIN" :
                               (esp_reset_reason() == 3) ? "PROGRAM esp_restart" :
                               (esp_reset_reason() == 4) ? "PANIC" :
                               (esp_reset_reason() == 5) ? "WDT INTERRUPT" :
                               (esp_reset_reason() == 6) ? "WDT TASK" :
                               (esp_reset_reason() == 7) ? "OTHER WDT" :
                               (esp_reset_reason() == 8) ? "DEEPSLEEP" :
                               (esp_reset_reason() == 9) ? "NOT STABLE VOLTAGE" :
                               (esp_reset_reason() == 10) ? "RESET BY SDI0" : "UNKNOWN"), BLACK, BACKGROUND_COLOR);
    drawString(13, 112, "Exit", BLACK, BACKGROUND_COLOR);
    diag_flag1 = 1;
  }
  if (listBefore != listnow)
  {
    listBefore = listnow;
    flag18 = 0;
  }
  if (millis() - lastpresstimer1 > 1000)
  {
    if (pressnow == 3 && flagpress == 0)
    {
      flagpress = 1;
      lastpress = millis();
      if (listnow == 0)
      {
        diag_preset = 0;
        selectorfunc = 12;
      }
      if (listnow == 1)
      {
        diag_preset = 1;
        selectorfunc = 12;
      }
      if (listnow == 2)
      {
        diag_preset = 2;
        selectorfunc = 12;
      }
      if (listnow == 3)
      {
        diag_preset = 3;
        selectorfunc = 12;
      }
      if (listnow == 4)
      {
        diag_preset = 4;
        selectorfunc = 12;
      }
      if (listnow == 5)
      {
        diag_preset = 5;
        selectorfunc = 12;
      }
      if (listnow == 6)
      {
        diag_preset = 6;
        selectorfunc = 12;
      }
    }
  }
  if (exitflag == 1 && pressnow == 3)
  {
    exitFunc();
  }
}
void diagnostic_process(uint8_t preset)
{
  if (preset == 0)
  {
    tft.fillScreen(0x0000);
    drawString(100, 13, "Diagnostic", WHITE, BACKGROUND_COLOR);
    drawString(13, 13, "testing radio:", WHITE, BACKGROUND_COLOR);
    drawString(13, 24, "nrf24l01: ...", WHITE, BACKGROUND_COLOR);
    if (radio.begin(&nrf24l01_spi) == 0)
    {
      drawString(60, 24, "retry", WHITE, BACKGROUND_COLOR);
      for (int i = 0; i < 5; i++)
      {
        nrf24l01_spi.begin(14, 12, 13, 15);
        if (!radio.begin(&nrf24l01_spi) && i == 4)
        {
          drawString(80, 24, "failed", WHITE, BACKGROUND_COLOR);
        }
        else
        {
          drawString(80, 24, "success", WHITE, BACKGROUND_COLOR);
          pass = true;
        }
      }
    }
    if (radio.begin(&nrf24l01_spi) == 1)
    {
      drawString(60, 24, "success", WHITE, BACKGROUND_COLOR);
      pass = true;
      radio.setPALevel(RF24_PA_LOW);
      radio.setChannel(76);
      Serial.println(radio.getPayloadSize());
      radio.startListening();
      vTaskDelay(100);
      radio.stopListening();
    }
    drawString(13, 35, "433 MHz radio: ...", WHITE, BACKGROUND_COLOR);
    LoRa_spi.begin(14, 17, 13, 26);
    LoRa_spi.setDataMode(SPI_MODE0);
    LoRa.setSPI(LoRa_spi);
    LoRa.setPins(LoRacs, -1, LoRaDIO0);
    if (!LoRa.begin(433E6))
    {
      drawString(60, 35, "retry", WHITE, BACKGROUND_COLOR);
      for (int i = 0; i < 5; i++)
      {
        LoRa_spi.begin(14, 17, 13, 26);
        LoRa_spi.setDataMode(SPI_MODE0);
        LoRa.setPins(26, -1, 32);
        if (!LoRa.begin(433E6) && i == 4)
        {
          drawString(80, 35, "failed", WHITE, BACKGROUND_COLOR);
        }
        else
        {
          drawString(80, 35, "success", WHITE, BACKGROUND_COLOR);
        }
      }
    }
    else
    {
      drawString(80, 35, "success", WHITE, BACKGROUND_COLOR);
    }
    LoRa.setSpreadingFactor(7);
    LoRa.setTxPower(14);
    drawString(13, 46, "IR: ", WHITE, BACKGROUND_COLOR);
    drawString(26, 46, "recieve...", WHITE, BACKGROUND_COLOR);
    uint16_t timer = millis();
    bool flagb = 0;
    while (millis() - timer < 10000)
    {
      if (digitalRead(IKreciever == LOW))
      {
        flagb = 1;
        drawString(50, 46, "OK", WHITE, BACKGROUND_COLOR);
        break;
      }
    }
    if (flagb == 0)
    {
      drawString(50, 46, "fail", WHITE, BACKGROUND_COLOR);
      pass = false;
    }
    drawString(26, 57, "transmit...", WHITE, BACKGROUND_COLOR);
    digitalWrite(IKtransmitter, HIGH);
    if (digitalRead(IKreciever))
    {
      drawString(50, 57, "OK", WHITE, BACKGROUND_COLOR);
      pass = true;
      digitalWrite(IKtransmitter, LOW);
    }
    else
    {
      drawString(50, 57, "fail", WHITE, BACKGROUND_COLOR);
      pass = false;
      digitalWrite(IKtransmitter, LOW);
    }
    SPI.endTransaction();
    drawString(13, 68, "SD-card speed: ...", WHITE, BACKGROUND_COLOR);
    // Keep the 20 MHz SD bus initialized by the preloader; do not remount at the default SPI speed.
    if (SD.cardSize() == 0) {
      drawString(60, 68, "failed", WHITE, BACKGROUND_COLOR);
      Serial.println("SD card is not available");
    } else {
      const char *quickTestPath = "/sd_quick_test.bin";
      uint8_t quickTestBuffer[1024];
      memset(quickTestBuffer, 0xA5, sizeof(quickTestBuffer));
      if (SD.exists(quickTestPath)) SD.remove(quickTestPath);
      File filetest = SD.open(quickTestPath, FILE_WRITE);
      if (!filetest) {
        drawString(60, 68, "failed", WHITE, BACKGROUND_COLOR);
      } else {
        uint32_t start = millis();
        uint32_t totalBytes = 0;
        while (millis() - start < 1000) {
          size_t bytesWritten = filetest.write(quickTestBuffer, sizeof(quickTestBuffer));
          totalBytes += bytesWritten;
          if (bytesWritten != sizeof(quickTestBuffer)) break;
          esp_task_wdt_reset();
        }
        filetest.flush();
        uint32_t elapsed = millis() - start;
        filetest.close();
        if (elapsed == 0) elapsed = 1;
        uint32_t speedKBs = (uint32_t)(((uint64_t)totalBytes * 1000ULL) / elapsed / 1024ULL);
        drawString(13, 68, "SD-card speed: " + String(speedKBs) + " KB/s", WHITE, BACKGROUND_COLOR);
        SD.remove(quickTestPath);
      }
    }
    /*drawString(13, 79, "RFID: ...", WHITE, BACKGROUND_COLOR);
    rfid_spi.begin(18, RFIDmiso, 23, RFIDSDA);
    mfrc522.PCD_Init();
    vTaskDelay(100);
    byte v = mfrc522.PCD_ReadRegister(mfrc522.VersionReg);
    if (v == 0x00 || v == 0xFF)
    {
      drawString(60, 79, "failed", WHITE, BACKGROUND_COLOR);
      pass = false;
    }
    else
    {
      drawString(60, 79, "success", WHITE, BACKGROUND_COLOR);
      pass = true;
    }
    drawString(90, 79, String(v, HEX), WHITE, BACKGROUND_COLOR);
    unsigned long startTime = millis();
    bool cardDetected = false;

    while (millis() - startTime < 5000)
    {
      if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial())
      {
        cardDetected = true;
        break;
      }
      vTaskDelay(250);
    }
    if (cardDetected)
    {
      drawString(13, 90, "RFID:  Card detected", WHITE, BACKGROUND_COLOR);
    }
    else
    {
      drawString(13, 90, "RFID:  No card detected", WHITE, BACKGROUND_COLOR);
    }
    mfrc522.PICC_HaltA(); */
    Dialog_message("Diagnostic", "Test completed", 0, "", "", "");
    selectorfunc = 0;
    exitFunc();
    mainmenu();
  }
  if (preset == 1)
  {
    tft.fillScreen(0x0000);
    drawString(100, 13, "Diagnostic", WHITE, BACKGROUND_COLOR);
    drawString(13, 13, "testing radio:", WHITE, BACKGROUND_COLOR);
    drawString(13, 24, "nrf24l01: ...", WHITE, BACKGROUND_COLOR);
    if (radio.begin(&nrf24l01_spi) == 0)
    {
      drawString(60, 24, "retry", WHITE, BACKGROUND_COLOR);
      for (int i = 0; i < 5; i++)
      {
        nrf24l01_spi.begin(14, 12, 13, 15);
        if (!radio.begin(&nrf24l01_spi) && i == 4)
        {
          drawString(80, 24, "failed", WHITE, BACKGROUND_COLOR);
        }
        else
        {
          drawString(80, 24, "success", WHITE, BACKGROUND_COLOR);
          pass = true;
        }
      }
    }
    if (radio.begin(&nrf24l01_spi) == 1)
    {
      drawString(60, 24, "success", WHITE, BACKGROUND_COLOR);
      pass = true;
      radio.setPALevel(RF24_PA_LOW);
      radio.setChannel(76);
      Serial.println(radio.getPayloadSize());
      radio.startListening();
      vTaskDelay(100);
      radio.stopListening();
    }
    drawString(13, 35, "433 MHz radio: ...", WHITE, BACKGROUND_COLOR);
    LoRa_spi.begin(14, 17, 13, 26);
    LoRa_spi.setDataMode(SPI_MODE0);
    LoRa.setSPI(LoRa_spi);
    LoRa.setPins(LoRacs, -1, LoRaDIO0);
    if (!LoRa.begin(433E6))
    {
      drawString(60, 35, "retry", WHITE, BACKGROUND_COLOR);
      for (int i = 0; i < 5; i++)
      {
        LoRa_spi.begin(14, 17, 13, 26);
        LoRa_spi.setDataMode(SPI_MODE0);
        LoRa.setPins(26, -1, 32);
        if (!LoRa.begin(433E6) && i == 4)
        {
          drawString(80, 35, "failed", WHITE, BACKGROUND_COLOR);
        }
        else
        {
          drawString(80, 35, "success", WHITE, BACKGROUND_COLOR);
        }
      }
    }
    else
    {
      drawString(80, 35, "success", WHITE, BACKGROUND_COLOR);
    }
    LoRa.setSpreadingFactor(7);
    LoRa.setTxPower(14);
    Dialog_message("Diagnostic", "Test completed", 0, "", "", "");
    selectorfunc = 0;
    exitFunc();
    mainmenu();
  }
  if (preset == 2)
  {
    tft.fillScreen(0x0000);
    drawString(100, 13, "Diagnostic", WHITE, BACKGROUND_COLOR);
    drawString(13, 13, "testing IR:", WHITE, BACKGROUND_COLOR);
    drawString(13, 24, "recieve...", WHITE, BACKGROUND_COLOR);
    uint16_t timer = millis();
    bool flagb = 0;
    while (millis() - timer < 10000)
    {
      if (digitalRead(IKreciever == LOW))
      {
        flagb = 1;
        drawString(50, 24, "OK", WHITE, BACKGROUND_COLOR);
        break;
      }
    }
    if (flagb == 0)
    {
      drawString(50, 24, "fail", WHITE, BACKGROUND_COLOR);
      pass = false;
    }
    drawString(26, 35, "transmit...", WHITE, BACKGROUND_COLOR);
    digitalWrite(IKtransmitter, HIGH);
    vTaskDelay(20);
    if (digitalRead(IKreciever))
    {
      drawString(50, 35, "OK", WHITE, BACKGROUND_COLOR);
      pass = true;
      digitalWrite(IKtransmitter, LOW);
    }
    else
    {
      drawString(50, 35, "fail", WHITE, BACKGROUND_COLOR);
    }
    Dialog_message("Diagnostic", "Test completed", 0, "", "", "");
    selectorfunc = 0;
    exitFunc();
    mainmenu();
  }
  /* if (preset == 3)
  {
    tft.fillScreen(0x0000);
    drawString(100, 13, "Diagnostic", WHITE, BACKGROUND_COLOR);
    drawString(13, 13, "testing RFID:", WHITE, BACKGROUND_COLOR);
    drawString(13, 24, "init...", WHITE, BACKGROUND_COLOR);
    SPI.begin();
    SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
    mfrc522.PCD_Init();
    vTaskDelay(100);
    byte v = mfrc522.PCD_ReadRegister(mfrc522.VersionReg);
    if (v == 0x00 || v == 0xFF)
    {
      drawString(60, 24, "failed", WHITE, BACKGROUND_COLOR);
      pass = false;
    }
    else
    {
      drawString(60, 24, "success", WHITE, BACKGROUND_COLOR);
      pass = true;
    }
    drawString(90, 24, String(v, HEX), WHITE, BACKGROUND_COLOR);
    unsigned long startTime = millis();
    bool cardDetected = false;
    while (millis() - startTime < 5000)
    {
      if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial())
      {
        cardDetected = true;
        break;
      }
      vTaskDelay(250);
    }
    if (cardDetected)
    {
      drawString(13, 35, "RFID:  Card detected", WHITE, BACKGROUND_COLOR);
    }
    else
    {
      drawString(13, 35, "RFID:  No card detected", WHITE, BACKGROUND_COLOR);
    }
    mfrc522.PICC_HaltA();
    Dialog_message("Diagnostic", "Test completed", 0, "", "", "");
    selectorfunc = 0;
    exitFunc();
    mainmenu();
  } */
  if (preset == 4)
  {
    if (!SD.exists("/temp/")) SD.mkdir("/temp");

    tft.fillScreen(0x0000);
    drawString(100, 24, "Diagnostic", WHITE, BACKGROUND_COLOR);
    drawString(13, 13, "test SD-card: Extended", WHITE, BACKGROUND_COLOR);
    tft.drawRect(13, 33, TFT_HEIGHT - 26, 15, TFT_RED);
    tft.drawRect(13, 52, TFT_HEIGHT - 26, 15, TFT_GREEN);
    tft.drawRect(13, 71, TFT_HEIGHT - 26, 15, TFT_BLUE);
    drawString(15, 37, "Write", WHITE, BLACK);
    drawString(15, 56, "Read", WHITE, BLACK);
    drawString(15, 75, "Volume", WHITE, BLACK);
    drawString(55, 75, String(SD.cardSize() / 1024 / 1024) + " MBytes", WHITE, BLACK);

    const char *testPath = "/temp/sdtest.bin";
    uint8_t testBuffer[1024];
    for (size_t i = 0; i < sizeof(testBuffer); i++) testBuffer[i] = (uint8_t)(i & 0xFF);

    uint32_t bestWriteKBs = 0;
    uint32_t bestReadKBs = 0;
    File tempfile;

    // Measure writes in full blocks instead of issuing one-byte writes.
    for (int run = 0; run < 5; run++) {
      if (SD.exists(testPath)) SD.remove(testPath);
      tempfile = SD.open(testPath, FILE_WRITE);
      if (!tempfile) {
        Dialog_message("SD error", "Cannot create benchmark file", 0);
        exitFunc();
        return;
      }

      uint32_t writtenBytes = 0;
      uint32_t startTime = millis();
      while (millis() - startTime < 500) {
        size_t written = tempfile.write(testBuffer, sizeof(testBuffer));
        writtenBytes += written;
        if (written != sizeof(testBuffer)) break;
        esp_task_wdt_reset();
      }
      tempfile.flush();
      uint32_t elapsed = millis() - startTime;
      tempfile.close();
      if (elapsed == 0) elapsed = 1;

      uint32_t writeKBs = (uint32_t)(((uint64_t)writtenBytes * 1000ULL) / elapsed / 1024ULL);
      bestWriteKBs = max(bestWriteKBs, writeKBs);
      tft.fillRect(80, 36, 55, 9, BLACK);
      drawString(80, 36, String(bestWriteKBs) + "KB/s", WHITE, BLACK);
    }

    // Read the actual file size and count bytes returned by read(), not read calls.
    for (int run = 0; run < 5; run++) {
      tempfile = SD.open(testPath, FILE_READ);
      if (!tempfile) {
        Dialog_message("SD error", "Cannot open benchmark file", 0);
        SD.remove(testPath);
        exitFunc();
        return;
      }

      uint32_t readBytes = 0;
      uint32_t startTime = millis();
      while (tempfile.available()) {
        size_t bytesRead = tempfile.read(testBuffer, sizeof(testBuffer));
        if (bytesRead == 0) break;
        readBytes += bytesRead;
        esp_task_wdt_reset();
      }
      uint32_t elapsed = millis() - startTime;
      tempfile.close();
      if (elapsed == 0) elapsed = 1;

      uint32_t readKBs = (uint32_t)(((uint64_t)readBytes * 1000ULL) / elapsed / 1024ULL);
      bestReadKBs = max(bestReadKBs, readKBs);
      tft.fillRect(80, 55, 55, 9, BLACK);
      drawString(80, 56, String(bestReadKBs) + "KB/s", WHITE, BLACK);
    }

    SD.remove(testPath);
    delay(1000);
    Dialog_message("Diagnostic", "Test completed", 0, "", "", "");
    selectorfunc = 0;
    exitFunc();
    mainmenu();
    return;
  }
  if (preset == 5)
  {
    tft.fillScreen(0x0000);
    drawString(100, 13, "Diagnostic", WHITE, BACKGROUND_COLOR);
    drawString(13, 13, "testing Wi-Fi:", WHITE, BACKGROUND_COLOR);
    drawString(13, 24, "Wi-Fi: ...", WHITE, BACKGROUND_COLOR);
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);
    int i = 0;
    while (WiFi.status() != WL_CONNECTED && i < 10)
    {
      vTaskDelay(500);
      i++;
    }
    if (WiFi.status() == WL_CONNECTED)
    {
      drawString(60, 24, "success", WHITE, BACKGROUND_COLOR);
      pass = true;
    }
    else
    {
      drawString(60, 24, "failed", WHITE, BACKGROUND_COLOR);
      pass = false;
    }
    // drawString(13, 35, "Bluetooth: ...", WHITE, BACKGROUND_COLOR);
    // SerialBT.begin("ESP32", 0);
    // uint16_t timer = millis();
    // hile(millis() - timer < 30000) {
    //   if (SerialBT.connected()) {
    //    drawString(60, 35, "connected", WHITE, BACKGROUND_COLOR);
    //     diag_flag4 = 1;
    //    SerialBT.end();
    //     break;
    //   }
    //  }
    // if (diag_flag4 == 0) {
    //   drawString(60, 35, "failed", WHITE, BACKGROUND_COLOR);
    //   pass = false;
    // }
    Dialog_message("Diagnostic", "Test completed", 0, "", "", "");
    selectorfunc = 0;
    exitFunc();
    mainmenu();
  }
  if (preset == 6)
  {
    tft.fillScreen(0x0000);
    drawString(100, 13, "Diagnostic", WHITE, BACKGROUND_COLOR);
    drawString(13, 13, String("Chip cores: " + String(ESP.getChipCores())), WHITE, BACKGROUND_COLOR);
    drawString(13, 24, String("Chip Rev: " + String(ESP.getChipRevision())), WHITE, BACKGROUND_COLOR);
    drawString(13, 35, String("Chip Mod: " + String(ESP.getChipModel())), WHITE, BACKGROUND_COLOR);
    drawString(13, 46, String("CPU freq: " + String(ESP.getCpuFreqMHz()) + " MHz"), WHITE, BACKGROUND_COLOR);
    drawString(13, 57, String("Flash chip mode: " + String(ESP.getFlashChipMode())), WHITE, BACKGROUND_COLOR);
    drawString(13, 68, String("Flash chip size: " + String(ESP.getFlashChipSize() / 1024) + " KB"), WHITE, BACKGROUND_COLOR);
    // drawString(13, 79, String("Heap: " + String(ESP.getFreeHeap() + "/" + ESP.getHeapSize())), WHITE, BACKGROUND_COLOR);
    drawString(13, 90, String("Free PSRAM: " + String(ESP.getFreePsram() / 1024) + " KB"), WHITE, BACKGROUND_COLOR);
    drawString(13, 101, String("Flash speed: " + String(ESP.getFlashChipSpeed())), WHITE, BACKGROUND_COLOR);
    vTaskDelay(3000);
    Dialog_message("Diagnostic", "Test completed", 0, "", "", "");
    selectorfunc = 0;
    exitFunc();
  }
  exitFunc();
  return;
}
int Dialog_message(const String title, const String message, int num_of_selections, const String sel1, const String sel2, const String sel3)
{
  if (num_of_selections < 0 || num_of_selections > 3) return 0;

  tft.fillRect(15, 15, TFT_HEIGHT - 30, TFT_WIDTH - 30, 0x9CF3);
  tft.drawRect(15, 15, TFT_HEIGHT - 30, TFT_WIDTH - 30, 0x0000);
  tft.setTextColor(0xB596);
  tft.fillRect(17, 17, 126, 15, 0x0014);
  tft.drawString(title, 50, 22);
  drawTextInDialog(message);
  tft.setTextColor(TFT_BLACK);
  drawJpeg("/ESP_EPTD/EPTD_ICONS/Dialog_Message/znak_voprosa.jpg", 24, 40);

  // Wait for the button that opened the dialog to be released.
  uint32_t releaseTimer = millis();
  while (pressnow != 0 && millis() - releaseTimer < 1000) {
    opros();
    yield();
    delay(10);
  }

  uint32_t dialogStartTime = millis();
  const uint32_t DIALOG_TIMEOUT = 30000;

  if (num_of_selections == 0) {
    while (millis() - dialogStartTime < 2500) {
      opros();
      if (pressnow != 0 && flagpress == 0) {
        flagpress = 1;
        lastpresstimer1 = millis();
        return 0;
      }
      yield();
      delay(20);
    }
    return 0;
  }

  int selected_item = 0;
  auto drawOptions = [&]() {
    const int y = 95;
    if (num_of_selections == 1) {
      tft.fillRect(55, y, 50, 12, 0x9CF3);
      tft.fillRect(55, y, 50, 12, 0x0014);
      tft.drawRect(55, y, 50, 12, TFT_BLACK);
      tft.setTextColor(TFT_WHITE, 0x0014);
      tft.drawString(sel1, 57, y);
    } else if (num_of_selections == 2) {
      const int xs[2] = {40, 85};
      const String labels[2] = {sel1, sel2};
      for (int i = 0; i < 2; i++) {
        uint16_t bg = (selected_item == i) ? 0x0014 : 0x9CF3;
        uint16_t fg = (selected_item == i) ? TFT_WHITE : TFT_BLACK;
        tft.fillRect(xs[i], y, 40, 12, bg);
        tft.drawRect(xs[i], y, 40, 12, TFT_BLACK);
        tft.setTextColor(fg, bg);
        tft.drawString(labels[i], xs[i] + 2, y);
      }
    } else {
      const int xs[3] = {35, 68, 101};
      const String labels[3] = {sel1, sel2, sel3};
      for (int i = 0; i < 3; i++) {
        uint16_t bg = (selected_item == i) ? 0x0014 : 0x9CF3;
        uint16_t fg = (selected_item == i) ? TFT_WHITE : TFT_BLACK;
        tft.fillRect(xs[i], y, 30, 12, bg);
        tft.drawRect(xs[i], y, 30, 12, TFT_BLACK);
        tft.setTextColor(fg, bg);
        tft.drawString(labels[i], xs[i] + 2, y);
      }
    }
  };

  drawOptions();
  while (millis() - dialogStartTime < DIALOG_TIMEOUT) {
    opros();
    if (millis() - lastpresstimer1 > 180 && flagpress == 0) {
      bool changed = false;
      if (pressnow == 2 && selected_item > 0) {
        selected_item--;
        changed = true;
      } else if (pressnow == 4 && selected_item < num_of_selections - 1) {
        selected_item++;
        changed = true;
      } else if (pressnow == 3) {
        flagpress = 1;
        lastpresstimer1 = millis();
        return selected_item + 1;
      }
      if (changed) {
        flagpress = 1;
        lastpresstimer1 = millis();
        drawOptions();
      }
    }
    yield();
    delay(20);
  }

  Serial.println("Dialog timeout!");
  return 0;
}
void drawTextInDialog(String text)
{
  tft.setTextColor(TFT_BLACK);
  tft.setTextSize(1);
  tft.setTextWrap(false);
  int textAreaX = 60;
  int textAreaY = 45;
  int textAreaW = 85;
  int textAreaH = 70;
  int cursorX = textAreaX;
  int cursorY = textAreaY;
  String currentWord = "";
  for (int i = 0; i <= text.length(); i++)
  {
    char c = text[i];
    if (c == ' ' || c == '\n' || i == text.length())
    {
      if (currentWord.length() > 0)
      {
        int wordWidth = tft.textWidth(currentWord);
        if (cursorX + wordWidth > textAreaX + textAreaW)
        {
          cursorX = textAreaX;
          cursorY += tft.fontHeight();
          if (cursorY + tft.fontHeight() > textAreaY + textAreaH)
          {
            tft.setCursor(cursorX, cursorY);
            tft.print("...");
            break;
          }
        }
        tft.setCursor(cursorX, cursorY);
        tft.print(currentWord);
        cursorX += wordWidth;
        if (c == ' ' && i < text.length())
        {
          int spaceWidth = tft.textWidth(" ");
          if (cursorX + spaceWidth <= textAreaX + textAreaW)
          {
            tft.setCursor(cursorX, cursorY);
            tft.print(" ");
            cursorX += spaceWidth;
          }
        }
        currentWord = "";
      }
    }
    else
    {
      currentWord += c;
    }
  }
}
void DEBUG(String parametr)
{
  if (parametr == "FLAGS")
  {
    Serial.print("Flags:");
    Serial.print("flag1: " + String(flag1) + "  ");
    Serial.print("flag2: " + String(flag2) + "  ");
    Serial.print("flag3: " + String(flag3) + "  ");
    Serial.print("flag4: " + String(flag4) + "  ");
    Serial.print("flag5: " + String(flag5) + "  ");
    Serial.print("flag6: " + String(flag6) + "  ");
    Serial.print("flag7: " + String(flag7) + "  ");
    Serial.print("flag8: " + String(flag8) + "  ");
    Serial.print("flag9: " + String(flag9) + "  ");
    Serial.print("flag10: " + String(flag10) + "  ");
    Serial.print("flag11: " + String(flag11) + "  ");
    Serial.print("flag12: " + String(flag12) + "  ");
    Serial.print("flag13: " + String(flag13) + "  ");
    Serial.print("flag14: " + String(flag14) + "  ");
    Serial.print("flag15: " + String(flag15) + "  ");
    Serial.print("flag16: " + String(flag16) + "  ");
    Serial.print("flag17: " + String(flag17) + "  ");
    Serial.print("flag18: " + String(flag18) + "  ");
    Serial.print("flag19: " + String(flag19) + "  ");
    Serial.print("flag20: " + String(flag20) + "  ");
    Serial.print("flag21: " + String(flag21) + "  ");
    Serial.print("flag22: " + String(flag22) + "  ");
    Serial.print("flag23: " + String(flag23) + "  ");
    Serial.print("flag24: " + String(flag24) + "  ");
    Serial.print("flag25: " + String(flag25) + "  ");
    Serial.println("flag26: " + String(flag26) + "  ");
  }
  if (parametr == "TIME")
  {
    Serial.print("Time: ");
    Serial.print(now.hour());
    Serial.print(":");
    Serial.print(now.minute());
    Serial.print(":");
    Serial.print(now.second());
    Serial.print(" ");
    Serial.print(now.day());
    Serial.print("/");
    Serial.print(now.month());
    Serial.print("/");
    Serial.println(now.year());
  }
  if (parametr == "CURSORS")
  {
    Serial.print("Cursors: ");
    Serial.print("xCurrent: " + String(xCurrent) + "  ");
    Serial.print("yCurrent: " + String(yCurrent) + "  ");
    Serial.print("xStep: " + String(xStep) + "  ");
    Serial.print("yStep: " + String(yStep) + "  ");
    Serial.print("xFlag: " + String(xFlag) + "  ");
    Serial.println("yFlag: " + String(yFlag) + "  ");
  }
  if (parametr == "LIST")
  {
    Serial.print("List: ");
    Serial.print("pressnow: " + String(pressnow) + "  ");
    Serial.print("listbefore:  " + String(listBefore) + "  ");
    Serial.println("listnow: " + String(listnow) + "  ");
  }
  if (parametr == "JOYSTICK")
  {
    Serial.print("Joystick: ");
    Serial.println("Analog Signal: " + String(analogRead(pinjoystick)) + "  ");
  }
}
void Timer() {
  static uint16_t gold = tft.color24to16(0xffd700);
  static uint16_t purple = tft.color24to16(0x6a0dad);
  static bool changetimeflag = 0;
  static uint32_t hours = 0;
  static uint32_t minutes = 0;
  static uint32_t seconds = 0;
  static uint8_t Xposition;
  if (listnow < 0) {listnow = 0;}
  if (listnow > 3) {listnow = 3;}
  if (listnow == 3) {exitflag = 1;} else {exitflag = 0;}
  if (timerSetFlag) {
    if (totalSecondsTimer != 0) {
      hours = totalSecondsTimer / 3600;
      minutes = (totalSecondsTimer - (3600 * hours)) / 60;
      seconds = (totalSecondsTimer - (3600 * hours) - (60 * minutes));
    }
  }
  if (!flag30) {
    flag30 = !flag30;
    tft.fillScreen(purple); //фиолетовый
    tft.fillRoundRect(3, 3, 154, 11, 5, gold); //золотой
    drawString(70, 5, "Timer", purple);
    drawString(20, 30, "Hours:minutes:seconds", gold);
  }
  if (!flag31) {
    flag31 = !flag31;
    if (changetimeflag) {
        drawString(2, 45, "*", gold, purple);
      } else {
        drawString(2, 45, "*", purple, purple);
      }
      tft.setTextSize(3);
      drawString(15, 45, ((hours < 10) ? "0" : "") + String(hours), (Xposition == 0 && listnow == 0) ? TFT_GREEN : gold, purple);
      drawString(47, 45, ":", gold, purple);
      drawString(63, 45, ((minutes < 10) ? "0" : "") + String(minutes), (Xposition == 1 && listnow == 0) ? TFT_GREEN : gold, purple);
      drawString(94, 45, ":", gold, purple);
      drawString(111, 45, ((seconds < 10) ? "0" : "") + String(seconds), (Xposition == 2 && listnow == 0) ? TFT_GREEN : gold, purple);
      tft.setTextSize(1);
      if (timerSetFlag == 0) {
      drawString(70, 75, "Set timer", gold, (listnow == 1) ? TFT_GREEN : purple);
      } else {
        drawString(70, 75, "Stop timer", gold, (listnow == 1) ? TFT_GREEN : purple);
      }
      drawString(70, 90, "Reset timer", gold, (listnow == 2) ? TFT_GREEN : purple);
      drawString(13, 112, "Exit", gold, (listnow == 3) ? TFT_GREEN : purple);
    }
  if (listBefore != listnow) {
    listBefore = listnow;
    needToRedrawTimer = 1;
  }
  if (millis() - lastpresstimer1 > 500) {
    if (pressnow == 2 && listnow == 0) {
      needToRedrawTimer = 1;
      if (Xposition != 0) {
      Xposition--;
      }
      lastpresstimer1 = millis();
    }
    if (pressnow == 4 && listnow == 0) {
      needToRedrawTimer = 1;
      if (Xposition != 2) {
        Xposition++;
      }
      lastpresstimer1 = millis();
    }
    if (listnow == 0 && pressnow == 3) {
      changetimeflag = !changetimeflag;
      flag31 = 0;
    }
    if (changetimeflag == 1) {
      listnow = listBefore;
      if (pressnow == 1) {
        lastpresstimer1 = millis();
        needToRedrawTimer = 1;
        switch (Xposition) {
          case 0:
          if (hours > 0) {hours--;}
          break;
          case 1:
          if (minutes > 0) {minutes--;}
          break;
          case 2:
          if (seconds > 0) {seconds--;}
          break;
        }
      }
      if (pressnow == 5) {
        lastpresstimer1 = millis();
        needToRedrawTimer = 1;
        switch (Xposition) {
          case 0:
          if (hours < 59) {hours++;}
          break;
          case 1:
          if (minutes < 59) {minutes++;}
          break;
          case 2:
          if (seconds < 59) {seconds++;}
          break;
        }
      }
    }
    if (pressnow == 3 && listnow == 1) {
      lastpresstimer1 = millis();
      needToRedrawTimer = 1;
      if (timerSetFlag == 0) {
      timerSetFlag = 1;
      totalSecondsTimer = (3600 * hours) + (60 * minutes) + seconds;
      } else {
        timerSetFlag = 0;
      }
    }
    if (pressnow == 3 && listnow == 2) {
      lastpresstimer1 = millis();
      needToRedrawTimer = 1;
      if (!timerSetFlag) {
        hours = 0;
        minutes = 0;
        seconds = 0;
        totalSecondsTimer = 0;
      }
    }
  }
  if (exitflag == 1 && pressnow == 3) {
    exitFunc();
    ZeroFlags();
  }
  if (needToRedrawTimer) {
    flag31 = 0;
    needToRedrawTimer = 0;
  }
}
void Stopwatch() {}
void loop()
{
  esp_task_wdt_reset();
  Serial.println("task stack in begin loop:" + String(uxTaskGetStackHighWaterMark(NULL)));
  yield();
  // DEBUG("LIST");
  opros();
  server.handleClient();
  static uint32_t lastFunctionCall = 0;
  if (millis() - lastFunctionCall > 7000)
  {
    Serial.println("WARNING: Function timeout!");
    selectorfunc = 0;
    exitFunc();
    clearArrLen();
    ZeroFlags();
    tft.init();
    lastFunctionCall = millis();
  }
    lastFunctionCall = millis();
  static uint32_t TimerAppMillis;
  if (timerSetFlag) {
    if (millis() - TimerAppMillis >= 1000) {
      TimerAppMillis = millis();
      if (totalSecondsTimer > 0) {
      totalSecondsTimer--;
      needToRedrawTimer = 1;
      }
    }
    if (totalSecondsTimer == 0) {
      timerSetFlag = 0;
      while (pressnow == 0) {
        static uint32_t animtmr;
        opros();
        static bool state;
        if (millis() - animtmr > 200) {
        tft.fillScreen((state == 0) ? TFT_WHITE : TFT_RED);
        tft.setTextFont(2);
        tft.setTextSize(2);
        drawString(3, 50, "The timer", (state == 1) ? TFT_WHITE : TFT_RED);
        drawString(3, 70, "went off!", (state == 1) ? TFT_WHITE : TFT_RED);
        tft.setTextFont(1);
        tft.setTextSize(1);
        drawString(7, 112, "press any button for exit", TFT_BLACK);
        state = !state;
        }
      }
      ZeroFlags();
    }
  }
  switch (selectorfunc)
  {
  case 0:
    mainmenu();
    //anim();
    break;
  case 1:
    Functions();
    //anim();
    break;
  case 2:
    Settings();
    //anim();
    break;
  case 3:
    K_File();
    break;
  case 4:
    break;
  case 5:
    radio433func();
    break;
  case 6:
    IRfunc();
    break;
  case 7:
    TimerAndStopwatchMenu();
    break;
  case 8:
    Wififunc();
    break;
  case 10:
    nrf24l01func();
    break;
  case 11:
    Diagnostics();
    break;
  case 12:
    diagnostic_process(diag_preset);
    break;
  case 13:
    setTimeDate();
    break;
  case 14:
    processSetTD();
    break;
  case 15:
    setBatterySettings();
    break;
  case 16:
    KILLRADIO();
    break;
  case 17:
    setSpeedofSpamming();
    break;
  case 18:
    setChannelsToAttack();
    break;
  case 19:
    attackNRF();
    break;
  case 20:
    changeUI();
    break;
  case 21:
    WIFIsettings();
    break;
  case 22:
    Timer();
    break;
  case 23:
    Stopwatch();
    break;
}
  if (beforetime != ttime)
  {
    beforetime = ttime;
    if (selectorfunc == 0)
    {
      if (DEUI == 0)
      {
        tft.fillRect(13, 101, 50, 10, 0xF3EC);
        tft.drawRect(13, 101, 39, 11, 0xFFFF);
        drawString(18, 103, formatTime(now.hour(), now.minute()), WHITE, 0xF3EC);
      }
      if (DEUI == 1)
      {
        tft.fillRect(52, 5, 45, 8, TFT_LIGHTGREY);
        drawString(52, 5, formatTime(now.hour(), now.minute()) + " " + String(daysOfTheWeek[now.dayOfTheWeek()]), BLACK);
      }
    }
  }
  Serial.println("task stack in end loop:" + String(uxTaskGetStackHighWaterMark(NULL)));
}
String selectFileWithExtension(String extension, String title)
{
  uint8_t oldSelector = selectorfunc;
  uint8_t oldListnow = listnow;
  bool oldExplorer = explorer;
  static std::vector<String> tempObjects;
  static std::vector<char> tempTypes;
  static int tempNumObjects = 0;
  static int tempCurrentPage = 0;
  static String tempCurrentPath = "/";
  static bool initialized = false;
  static int selectedIndex = 0;
  static int scrollOffset = 0;
  if (!initialized)
  {
    tempCurrentPath = (extension == ".ir") ? "/ESP_EPTD/" : "/";
    tempCurrentPage = 0;
    selectedIndex = 0;
    scrollOffset = 0;
    tempObjects.clear();
    tempTypes.clear();
    tempNumObjects = 0;
    initialized = true;
  }
  const int ITEMS_PER_PAGE = 6;
  int totalPages = 1;
  bool exit = false;
  String result = "";
  while (!exit)
  {
    static bool needToRedraw = 1;
    if (tempObjects.empty())
    {
      File root = SD.open(tempCurrentPath);
      if (tempCurrentPath != "/") {
        tempObjects.push_back("..");
        tempTypes.push_back('D');
        tempNumObjects++;
      }
      if (root)
      {
        File file = root.openNextFile();
        while (file)
        {
          String fullName = String(file.name());
          String fileName = fullName;
          int lastSlash = fileName.lastIndexOf('/');
          if (lastSlash >= 0) fileName = fileName.substring(lastSlash + 1);
          if (fileName.length() > 0 && fileName[0] != '.')
          {
            bool shouldAdd = file.isDirectory();
            if (!shouldAdd)
            {
              int dotIndex = fileName.lastIndexOf('.');
              if (dotIndex > 0)
              {
                String fileExt = fileName.substring(dotIndex);
                fileExt.toLowerCase();
                shouldAdd = (extension == "" || fileExt == extension);
              }
              else shouldAdd = (extension == "");
            }
            if (shouldAdd)
            {
              tempObjects.push_back(fileName);
              tempTypes.push_back(file.isDirectory() ? 'D' : 'F');
              tempNumObjects++;
            }
          }
          file = root.openNextFile();
          yield();
        }
        root.close();
      }
      totalPages = (tempNumObjects + ITEMS_PER_PAGE - 1) / ITEMS_PER_PAGE;
      if (totalPages < 1) totalPages = 1;
      needToRedraw = 1;
    }
    if (needToRedraw)
    {
      tft.fillScreen(TFT_WHITE);
      tft.fillRect(0, 0, TFT_HEIGHT, 20, 0x55BF);
      tft.drawString(title, (TFT_HEIGHT - tft.textWidth(title)) / 2, 5);
      tft.drawFastHLine(0, 20, TFT_HEIGHT, TFT_BLACK);
      String displayPath = tempCurrentPath;
      if (displayPath.length() > 30)
      {
        displayPath = "..." + displayPath.substring(displayPath.length() - 27);
      }
      tft.drawString(displayPath, 5, 22);
      tft.drawFastHLine(0, 32, TFT_HEIGHT, TFT_BLACK);
      String filterText = extension == "" ? "All files" : extension;
      tft.drawString("Filter: " + filterText, TFT_HEIGHT - 70, 22);
      for (int i = 0; i < ITEMS_PER_PAGE; i++)
      {
        int yPos = 35 + (12 * i);
        tft.drawRect(5, yPos, TFT_HEIGHT - 10, 12, TFT_BLACK);
      }
      int startIdx = tempCurrentPage * ITEMS_PER_PAGE;
      for (int i = 0; i < ITEMS_PER_PAGE && (startIdx + i) < tempNumObjects; i++)
      {
        int idx = startIdx + i;
        int yPos = 36 + (12 * i);
        if (idx == selectedIndex)
        {
          tft.fillRect(6, yPos, TFT_HEIGHT - 12, 11, TFT_BLUE);
        }
        uint16_t color = TFT_BLACK;
        String displayName = tempObjects[idx];
        if (displayName.length() > 25)
        {
          displayName = displayName.substring(0, 22) + "...";
        }
        tft.setTextColor(color);
        tft.setCursor(8, yPos + 1);
        tft.print(displayName);
        if (tempTypes[idx] == 'F')
        {
          String fullPath = normalizePath(tempCurrentPath + "/" + tempObjects[idx]);
          File f = SD.open(fullPath);
          if (f)
          {
            uint32_t size = f.size();
            f.close();
            String sizeStr;
            if (size < 1024)
              sizeStr = String(size) + " B";
            else if (size < 1024 * 1024)
              sizeStr = String(size / 1024) + " KB";
            else
              sizeStr = String(size / (1024 * 1024)) + " MB";
            tft.drawString(sizeStr, TFT_HEIGHT - 50, yPos + 1);
          }
        }
      }
      String pageInfo = "Page " + String(tempCurrentPage + 1) + "/" + String(totalPages);
      tft.drawString(pageInfo, TFT_HEIGHT - 60, TFT_WIDTH - 18);
      needToRedraw = 0;
    }
    opros();
    if (millis() - lastpresstimer1 > 300)
    {
      lastpresstimer1 = millis();
      if (pressnow == 1)
      {
        needToRedraw = 1;
        if (selectedIndex > 0)
        {
          selectedIndex--;
          if (selectedIndex < tempCurrentPage * ITEMS_PER_PAGE)
          {
            tempCurrentPage--;
          }
        }
      }
      else if (pressnow == 5)
      {
        needToRedraw = 1;
        if (selectedIndex < tempNumObjects - 1)
        {
          selectedIndex++;
          if (selectedIndex >= (tempCurrentPage + 1) * ITEMS_PER_PAGE)
          {
            tempCurrentPage++;
          }
        }
      }
      else if (pressnow == 3 && flagpress == 0)
      {
        flagpress = 1;
        needToRedraw = 1;
        if (selectedIndex < tempNumObjects)
        {
          if (tempTypes[selectedIndex] == 'D')
          {
            String folderName = tempObjects[selectedIndex];
            if (folderName == "..")
            {
              int lastSlash = tempCurrentPath.lastIndexOf('/');
              if (lastSlash > 0)
              {
                tempCurrentPath = tempCurrentPath.substring(0, lastSlash);
              }
              else
              {
                tempCurrentPath = "/";
              }
            }
            else
            {
              if (!tempCurrentPath.endsWith("/"))
                tempCurrentPath += "/";
              tempCurrentPath += folderName;
            }
            tempObjects.clear();
            tempTypes.clear();
            tempNumObjects = 0;
            tempCurrentPage = 0;
            selectedIndex = 0;
            scrollOffset = 0;
          }
          else
          {
            result = normalizePath(tempCurrentPath + "/" + tempObjects[selectedIndex]);
            exit = true;
          }
        }
      }
      else if (pressnow == 2 && flagpress == 0)
      {
        flagpress = 1;
        exit = true;
        result = "";
      }
    }
    delay(20);
  }
  initialized = false;
  tempObjects.clear();
  tempTypes.clear();

  ZeroFlags();
  return result;
}
String selectFileSimple(String extension, String prompt)
{
  String filePath = selectFileWithExtension(extension, prompt);

  if (filePath != "")
  {
    int result = Dialog_message("File selected",
                                "Selected:\n" + filePath + "\nUse this file?",
                                2, "Yes", "No");
    if (result != 1)
    {
      return "";
    }
  }

  return filePath;
}
void JPGViewer_process(String path)
{
  opros();
  static String FILENAME;
  if (!flag3) {
    flag3 = !flag3;
    File file = SD.open(path, FILE_READ);
    String filename = file.name();
    file.close();
    filename = filename.substring(0, filename.lastIndexOf("."));
    if (utf8len(filename) > 23)
    {
      filename = filename.substring(0, 22);
      filename = "-" + filename + "-";
    }
    else
    {
      while (utf8len(filename) > 25)
      {
        filename = "-" + filename + "-";
      }
    }
    FILENAME = filename;
  }
  if (!flag1) {
    flag1 = !flag1;
    tft.fillScreen(TFT_BLACK);
    File file = SD.open(path);
    uint16_t imgWidth, imgHeight;
    uint8_t x = 0;
    uint8_t y = 0;
    uint8_t sizeDivisor = 1;
  if (file)
  {
    JRESULT res = TJpgDec.getSdJpgSize(&imgWidth, &imgHeight, path);
    if (imgHeight > TFT_WIDTH || imgWidth > TFT_HEIGHT) {
      float k1 = imgHeight / TFT_WIDTH;
      float k2 = imgWidth / TFT_HEIGHT;
      float maxk = max(k1, k2);
      if (maxk <= 2.0f) {TJpgDec.setJpgScale(2); sizeDivisor = 2;}
      else if (maxk <= 4.0f) {TJpgDec.setJpgScale(4); sizeDivisor = 4;}
      else {TJpgDec.setJpgScale(8); sizeDivisor = 8;}
    }
    if (imgWidth / sizeDivisor < TFT_HEIGHT) {
      x = (TFT_HEIGHT - imgWidth / sizeDivisor) / 2;
    }
    if (imgHeight / sizeDivisor < TFT_WIDTH) {
      y = (TFT_WIDTH - imgHeight / sizeDivisor) / 2;
    }
    TJpgDec.drawSdJpg(x, y, file);
    TJpgDec.setJpgScale(1);
    file.close();
  }
  }
  if (!flag2) {
    flag2 = !flag2;
    tft.fillRect(0, 0, TFT_HEIGHT, 11, TFT_WHITE);
    tft.drawCentreString(FILENAME, TFT_HEIGHT / 2, 2, 1);
    tft.fillRoundRect(0, TFT_WIDTH - 11, TFT_HEIGHT, 11, 5, TFT_WHITE);
    drawString(4, TFT_WIDTH - 9, "press: ", TFT_BLACK);
    drawString(41, TFT_WIDTH - 9, "UP", TFT_RED);
    drawString(53, TFT_WIDTH - 9, "for EXIT", TFT_BLACK);
  }
  if (millis() - lastpresstimer1 > 500) {
    if (pressnow == 1) {
      exitflag = 1;
    }
  }
  if (exitflag) {
    FILENAME = "";
    exitFunc();
    exitrequest = 1;
  }
}
int utf8len(const String &str)
{
  int len = 0;
  for (size_t i = 0; i < str.length(); i++)
  {
    uint8_t c = str[i];
    if (c < 0x80 || c >= 0xC0)
      len++;
  }
  return len;
}
String obrezat(const String &str, int maxChars)
{
  int count = 0;
  for (size_t i = 0; i < str.length(); i++)
  {
    uint8_t c = str[i];
    if (c < 0x80 || c >= 0xC0)
    {
      count++;
      if (count > maxChars)
      {
        return str.substring(0, i);
      }
    }
  }
  return str;
}
void replaceLineInFile(const char *path, size_t lineIndex, const String &newLine)
{
  if (textFile)
    textFile.close();
  File src = SD.open(path, FILE_READ);
  if (!src)
    return;
  File dst = SD.open("/temp.txt", FILE_WRITE);
  if (!dst)
  {
    src.close();
    return;
  }
  size_t currentLine = 0;
  while (src.available())
  {
    String line = readLine(src);
    if (currentLine == lineIndex)
    {
      dst.println(newLine);
    }
    else
    {
      dst.println(line);
    }
    currentLine++;
  }
  src.close();
  dst.close();
  SD.remove(path);
  SD.rename("/temp.txt", path);
  textFile = SD.open(path, FILE_READ);
  buildLineIndex(textFile);
}
String readLine(File &file)
{
  String line = "";
  while (file.available())
  {
    char ch = file.read();
    if (ch == '\n')
      break;
    if (ch != '\r')
      line += ch;
  }
  return line;
}
void buildLineIndex(File file)
{
  file.seek(0);
  std::vector<int>().swap(BeginsOfStr);
  BeginsOfStr.push_back(0);
  while (file.available())
  {
    if (file.find("\n"))
    {
      BeginsOfStr.push_back(file.position());
    }
    else
    {
      break;
    }
  }
}
String utf8substring(const String &str, int charOffset)
{
  int count = 0;
  for (size_t i = 0; i < str.length(); i++)
  {
    uint8_t c = str[i];
    if (c < 0x80 || c >= 0xC0)
    {
      if (count == charOffset)
      {
        return str.substring(i);
      }
      count++;
    }
  }
  return "";
}
void TextILO_process(String path)
{
  opros();
  static bool initflag;
  static bool actionmenu;
  static int activeElement;
  static bool rwState;
  static bool actflag;
  static int maxPages;
  static int currentPage;
  static int countofstr;
  static bool erasedPending;
  static String workingPath;
  if (initflag == 0)
  {
    textILO_srcpath = path;
    initflag = 1;
    actionmenu = 0;
    activeElement = 0;
    rwState = 0;
    actflag = 0;
    maxPages = 0;
    currentPage = 0;
    erasedPending = false;
    workingPath = path;
  }
  textFile = SD.open(workingPath);
  if (!flag5)
  {
    textFile.seek(0);
    std::vector<int>().swap(BeginsOfStr);
    BeginsOfStr.push_back(0);
    while (textFile.available())
    {
      if (textFile.find("\n"))
      {
        BeginsOfStr.push_back(textFile.position());
      }
      else
      {
        break;
      }
    }
    flag5 = !flag5;
  }
  countofstr = BeginsOfStr.size();
  currentVidimstr = Ycurrentposition;
  if (currentVidimstr < 0)
  {
    currentVidimstr = 0;
    if (beginNumStr > 0)
    {
      beginNumStr--;
      flag4 = 0;
    }
  }
  if (currentVidimstr > 10)
  {
    currentVidimstr = 10;
    if (beginNumStr + 10 < countofstr)
    {
      beginNumStr++;
      flag4 = 0;
    }
  }
  Ycurrentposition = currentVidimstr;
  if (countofstr < 12)
  {
    endNumStr = countofstr;
  }
  else
  {
    endNumStr = beginNumStr + 11;
  }
  if (!flag1)
  {
    tft.fillScreen(TFT_BLACK);
    tft.setTextColor(TFT_WHITE);
    /*-----NAME-----
    ~
    ~
    ~
    ~
    ~
    ~
    ~
    ~
    ----ACT.MENU----
    */
    String filename = textFile.name();
    filename = filename.substring(0, filename.lastIndexOf("."));
    if (utf8len(filename) > 23)
    {
      filename = filename.substring(0, 22);
      filename = "-" + filename + "-";
    }
    else
    {
      while (utf8len(filename) > 25)
      {
        filename = "-" + filename + "-";
      }
    }
    tft.drawRect(0, 0, TFT_HEIGHT, 11, TFT_WHITE);
    tft.drawCentreString(filename, TFT_HEIGHT / 2, 2, 1);
    flag1 = !flag1;
  }
  if (!flag2)
  {
    tft.drawRect(0, TFT_WIDTH - 11, TFT_HEIGHT, 11, TFT_WHITE);
    drawString(6, TFT_WIDTH - 9, "Save", (activeElement == 1) ? TFT_BLACK : TFT_WHITE);
    drawString(36, TFT_WIDTH - 9, "Close", (activeElement == 2) ? TFT_BLACK : TFT_WHITE);
    drawString(70, TFT_WIDTH - 9, "Erase", (activeElement == 3) ? TFT_BLACK : TFT_WHITE);
    if (rwState == 0)
      drawString(125, TFT_WIDTH - 9, "ReadM", (activeElement == 4) ? TFT_BLACK : TFT_WHITE);
    if (rwState == 1)
      drawString(125, TFT_WIDTH - 9, "WriteM", (activeElement == 4) ? TFT_BLACK : TFT_WHITE);
    flag2 = !flag2;
  }
  if (!flag3)
  {
    textFile.seek(0);
    filestrposition = 0;
    flag3 = !flag3;
  }
  static int lineLengths[11];
  if (!flag4)
  {
    tft.fillRect(0, 13, TFT_HEIGHT, 100, TFT_BLACK);
    for (int i = beginNumStr, j = 0; i < endNumStr; i++, j++)
    {
      textFile.seek(BeginsOfStr[i]);
      String curS = textFile.readStringUntil('\n');
      int fullLen = utf8len(curS);
      lineLengths[j] = fullLen;
      if (fullLen > 0)
        maxPages = max(maxPages, (fullLen - 1) / 25);
      filestrposition = i;
      int pageOffset = 25 * currentPage;
      drawString(2, 13 + (9 * j), "~", TFT_WHITE);
      String pageText = utf8substring(curS, pageOffset);
      if (utf8len(pageText) > 25)
      {
        pageText = obrezat(pageText, 25);
      }
      drawString(8, 13 + (9 * j), pageText, TFT_WHITE);
    }
    int numVis = endNumStr - beginNumStr;
    if (Ycurrentposition >= 0 && Ycurrentposition < numVis)
    {
      int lineLen = lineLengths[Ycurrentposition];
      int maxX = (lineLen > 25 * currentPage) ? min(24, lineLen - 25 * currentPage - 1) : 0;
      if (Xcurrentposition > maxX)
        Xcurrentposition = maxX;
    }
    flag4 = !flag4;
  }
  {
    static uint32_t cursorBlinkTimer = 0;
    static bool cursorVisible = true;
    static int prevCursorX = -1;
    static int prevCursorY = -1;
    if (millis() - cursorBlinkTimer > 500)
    {
      cursorBlinkTimer = millis();
      cursorVisible = !cursorVisible;
    }
    if (actionmenu == 0 && Ycurrentposition >= 0 && Ycurrentposition <= 10)
    {
      int cursorX = 8 + Xcurrentposition * 6;
      int cursorY = 13 + Ycurrentposition * 9;
      if (prevCursorX >= 0 && (prevCursorX != cursorX || prevCursorY != cursorY))
      {
        tft.fillRect(prevCursorX - 1, prevCursorY + 7, 7, 2, TFT_BLACK);
      }
      tft.fillRect(cursorX - 1, cursorY + 7, 7, 2, cursorVisible ? TFT_GREEN : TFT_BLACK);
      prevCursorX = cursorX;
      prevCursorY = cursorY;
    }
    else if (prevCursorX >= 0)
    {
      tft.fillRect(prevCursorX - 1, prevCursorY + 7, 7, 2, TFT_BLACK);
      prevCursorX = -1;
      prevCursorY = -1;
    }
  }
  if (millis() - lastpresstimer1 > 80)
  {
    lastpresstimer1 = millis();
    if (actionmenu == 0)
    {
      if (pressnow == 3 && flagpress == 0)
      {
        flagpress = 1;
        if (rwState == 1)
        {
          int lineIdx = beginNumStr + currentVidimstr;
          if (lineIdx >= 0 && lineIdx < countofstr)
          {
            textFile.seek(BeginsOfStr[lineIdx]);
            String currentStr = textFile.readStringUntil('\n');
            if (currentStr.endsWith("\r"))
              currentStr.remove(currentStr.length() - 1);
            keyboardActive = 1;
            String newStr = keyboard("", currentStr);
            if (newStr != currentStr)
            {
              replaceLineInFile(workingPath.c_str(), lineIdx, newStr);
            }
            flag4 = 0;
            flag1 = 0;
            flag2 = 0;
          }
        }
        else
        {
          tft.fillRect(0, TFT_WIDTH - 11, TFT_HEIGHT, 11, TFT_BLACK);
          drawString(6, TFT_WIDTH - 9, "Read-only! ReadM->WriteM", TFT_RED);
          delay(500);
          tft.fillRect(0, TFT_WIDTH - 11, TFT_HEIGHT, 11, TFT_BLACK);
          flag2 = 0;
        }
      }
      if (pressnow == 1)
      {
        flagpress = 1;
        if (Ycurrentposition == 0 && beginNumStr == 0)
        {
          actionmenu = 1;
          actflag = 0;
          activeElement = 1;
        }
        else
        {
          Ycurrentposition--;
        }
      }
      if (pressnow == 5)
      {
        flagpress = 1;
        Ycurrentposition++;
      }
      if (pressnow == 2)
      {
        flagpress = 1;
        bool atLineStart = (Xcurrentposition == 0 && currentPage == 0);
        if (atLineStart)
        {
          if (Ycurrentposition > 0)
          {
            Ycurrentposition--;
            int numVis = endNumStr - beginNumStr;
            int prevLen = (Ycurrentposition >= 0 && Ycurrentposition < numVis) ? lineLengths[Ycurrentposition] : 0;
            int lastCol = (prevLen == 0) ? 0 : (prevLen - 1);
            currentPage = lastCol / 25;
            Xcurrentposition = lastCol % 25;
            flag4 = 0;
          }
        }
        else if (Xcurrentposition == 0)
        {
          if (currentPage > 0)
          {
            Xcurrentposition = 24;
            currentPage--;
            flag4 = 0;
          }
        }
        else
        {
          Xcurrentposition--;
        }
      }
      if (pressnow == 4)
      {
        flagpress = 1;
        int numVis = endNumStr - beginNumStr;
        int curLineLen = (Ycurrentposition >= 0 && Ycurrentposition < numVis) ? lineLengths[Ycurrentposition] : 0;
        int absCol = 25 * currentPage + Xcurrentposition;
        bool atLineEnd = (curLineLen == 0) ? (absCol == 0) : (absCol >= curLineLen - 1);
        if (atLineEnd)
        {
          if (beginNumStr + Ycurrentposition + 1 < countofstr)
          {
            Ycurrentposition++;
            Xcurrentposition = 0;
            currentPage = 0;
            flag4 = 0;
          }
        }
        else if (Xcurrentposition == 24)
        {
          if (currentPage < maxPages)
          {
            Xcurrentposition = 0;
            currentPage++;
            flag4 = 0;
          }
        }
        else
        {
          int maxX = min(24, max(0, curLineLen - 25 * currentPage - 1));
          if (Xcurrentposition < maxX)
          {
            Xcurrentposition++;
          }
        }
      }
    }
    if (actionmenu)
    {
      if (actflag == 0)
      {
        switch (activeElement)
        {
        case 1:
          tft.fillRect(0, TFT_WIDTH - 11, TFT_HEIGHT, 11, TFT_BLACK);
          tft.fillRoundRect(5, TFT_WIDTH - 10, 24, 9, 5, TFT_DARKGREY);
          flag2 = 0;
          break;
        case 2:
          tft.fillRect(0, TFT_WIDTH - 11, TFT_HEIGHT, 11, TFT_BLACK);
          tft.fillRoundRect(35, TFT_WIDTH - 10, 30, 9, 5, TFT_DARKGREY);
          flag2 = 0;
          break;
        case 3:
          tft.fillRect(0, TFT_WIDTH - 11, TFT_HEIGHT, 11, TFT_BLACK);
          tft.fillRoundRect(69, TFT_WIDTH - 10, 30, 9, 5, TFT_DARKGREY);
          flag2 = 0;
          break;
        case 4:
          tft.fillRect(0, TFT_WIDTH - 11, TFT_HEIGHT, 11, TFT_BLACK);
          tft.fillRoundRect(124, TFT_WIDTH - 10, 30, 9, 5, TFT_DARKGREY);
          flag2 = 0;
          break;
        }
        actflag = 1;
      }
      if (pressnow == 3 && flagpress == 0)
      {
        actflag = 0;
        switch (activeElement)
        {
        case 1:
          if (erasedPending)
          {
            textFile.close();
            SD.remove(path);
            copyFile(workingPath, path);
            SD.remove(workingPath);
            workingPath = path;
            erasedPending = false;
            Xcurrentposition = 0;
            Ycurrentposition = 0;
            beginNumStr = 0;
            currentPage = 0;
            maxPages = 0;
            flag1 = 0;
            flag4 = 0;
            flag5 = 0;
          }
          tft.fillRect(0, TFT_WIDTH - 11, TFT_HEIGHT, 11, TFT_BLACK);
          drawString(6, TFT_WIDTH - 9, "Saved!", TFT_GREEN);
          delay(400);
          flag2 = 0;
          break;
        case 2:
          exitflag = 1;
          break;
        case 3:
          if (rwState == 1)
          {
            textFile.close();
            if (erasedPending)
              SD.remove(workingPath);
            workingPath = "/textILO_temp_file.txt";
            SD.remove(workingPath);
            textFile = SD.open(workingPath, FILE_WRITE);
            textFile.close();
            erasedPending = true;
            Xcurrentposition = 0;
            Ycurrentposition = 0;
            beginNumStr = 0;
            currentPage = 0;
            maxPages = 0;
            flag1 = 0;
            flag4 = 0;
            flag5 = 0;
            tft.fillRect(0, TFT_WIDTH - 11, TFT_HEIGHT, 11, TFT_BLACK);
            drawString(6, TFT_WIDTH - 9, "Erased (unsaved)", TFT_ORANGE);
          }
          else
          {
            tft.fillRect(0, TFT_WIDTH - 11, TFT_HEIGHT, 11, TFT_BLACK);
            drawString(6, TFT_WIDTH - 9, "Read-only! Can't erase", TFT_RED);
          }
          delay(400);
          flag2 = 0;
          break;
        case 4:
          rwState = !rwState;
          flag2 = 0;
          break;
        }
      }
      if (activeElement > 4)
        activeElement = 4;
      if (activeElement < 1)
        activeElement = 1;
      if (pressnow == 2 && flagpress == 0 && activeElement > 1)
      {
        flagpress = 1;
        activeElement--;
        actflag = 0;
      }
      if (pressnow == 4 && flagpress == 0 && activeElement < 4)
      {
        flagpress = 1;
        activeElement++;
        actflag = 0;
      }
      if (pressnow == 5)
      {
        flagpress = 1;
        actflag = 0;
        actionmenu = 0;
        activeElement = 0;
      }
    }
  }

  if (exitflag)
  {
    textFile.close();
    if (erasedPending)
    {
      SD.remove(workingPath);
      erasedPending = false;
    }
    workingPath = "";
    actionmenu = 0;
    actflag = 0;
    activeElement = 1;
    maxPages = 0;
    currentPage = 0;
    rwState = 0;
    Xcurrentposition = 0;
    Ycurrentposition = 0;
    beginNumStr = 0;
    initflag = 0;
    flag1 = 0;
    flag2 = 0;
    flag3 = 0;
    flag4 = 0;
    flag5 = 0;
    exitFunc();
    exitrequest = 1;
    return;
  }
  // debug:
  /* Serial.println("Xcurrentposition " + String(Xcurrentposition));
  Serial.println("Ycurrentposition " + String(Ycurrentposition));
  Serial.println("rwState " + String(rwState));
  Serial.println("maxPages " + String(maxPages));
  Serial.println("modeflag " + String(modeflag));
  Serial.println("actflag " + String(actflag));
  Serial.println("activeElement " + String(activeElement));
  Serial.println("currentVidimstr " + String(currentVidimstr));
  Serial.println("countofstr " + String(countofstr));
  Serial.println("currentPage " + String(currentPage));
  Serial.println("beginnumstr " + String(beginNumStr));
  Serial.println("endnumstr " + String(endNumStr)); */
}
bool copyFile(const String srcPath, const String dstPath)
{
  File src = SD.open(srcPath, FILE_READ);
  if (!src)
    return false;

  File dst = SD.open(dstPath, FILE_WRITE);
  if (!dst)
  {
    src.close();
    return false;
  }

  while (src.available())
  {
    size_t bytesRead = src.read(buffer1, BUFFER_SIZE);
    dst.write(buffer1, bytesRead);
  }

  src.close();
  dst.close();
  return true;
}
void FileExec(String path)
{
  String extension = path.substring(path.lastIndexOf("."));
  exitrequest = 0;
  if (extension == ".txt" || extension == ".dat")
  {
    while (exitrequest == 0)
    {
      TextILO_process(path);
    }
  }
  else if (extension == ".jpg")
  {
    while (exitrequest == 0) {
    JPGViewer_process(path);
    }
  }
  else if (extension == ".wav")
  {
    sound.setVolume(0.1f);
    while(exitrequest == 0) {
      ESPAV(path);
    }
  }
  else
  {
    Dialog_message("Unknown Extens.", "The device cannot open this file type (for now)", 0);
    exitFunc();
  }
}
static String getExtLower(const String& name) {
  int dot = name.lastIndexOf('.');
  if (dot < 0 || dot == (int)name.length() - 1) return "";
  String ext = name.substring(dot + 1);
  ext.toLowerCase();
  return ext;
}
static void sortObjects(int mode) {
  if (Objects.empty()) return;

  std::vector<int> idx(Objects.size());
  for (size_t i = 0; i < idx.size(); i++) idx[i] = (int)i;

  std::sort(idx.begin(), idx.end(), [&](int a, int b) {
    bool aDir = (Object_types[a] == 'D');
    bool bDir = (Object_types[b] == 'D');
    if (aDir != bDir) return aDir;

    String na = Objects[a]; na.toLowerCase();
    String nb = Objects[b]; nb.toLowerCase();

    switch (mode) {
      case SORT_NAME_ASC:  return na < nb;
      case SORT_NAME_DESC: return na > nb;
      case SORT_EXT_ASC: {
        String ea = getExtLower(Objects[a]);
        String eb = getExtLower(Objects[b]);
        if (ea == eb) return na < nb;
        return ea < eb;
      }
      case SORT_EXT_DESC: {
        String ea = getExtLower(Objects[a]);
        String eb = getExtLower(Objects[b]);
        if (ea == eb) return na < nb;
        return ea > eb;
      }
    }
    return false;
  });

  std::vector<String> newObj(Objects.size());
  std::vector<char>   newTyp(Object_types.size());
  for (size_t i = 0; i < idx.size(); i++) {
    newObj[i] = Objects[idx[i]];
    newTyp[i] = Object_types[idx[i]];
  }
  Objects.swap(newObj);
  Object_types.swap(newTyp);
  flag10 = false;
  //flag11 = false;
  flag12 = false;
  flag13 = false;
  flag14 = false;
  currentPage = 0;
  listnow    = 1;
  lastPage   = -1;
}
void drawSortMenu() {
  const int ITEMS = 4;
  const char* labels[ITEMS] = { "Name A-Z", "Name Z-A", "Ext A-Z", "Ext Z-A" };

  static bool drawn   = false;
  static int  lastPos = -1;

  if (!drawn) {
    tft.fillRect(15, 25, 130, 75, 0xCE79);
    tft.drawRect(15, 25, 130, 75, TFT_BLACK);
    tft.drawRect(16, 26, 128, 73, TFT_BLACK);
    drawString(55, 28, "SORT", TFT_BLACK);
    tft.drawFastHLine(16, 37, 128, TFT_BLACK);
    drawn   = true;
    lastPos = -1;
  }

  if (lastPos != sortMenuPos) {
    for (int i = 0; i < ITEMS; i++) {
      int y = 40 + i * 12;
      tft.fillRect(18, y, 124, 11, 0xCE79);
      if (i == sortMenuPos)
        tft.fillRectHGradient(18, y, 124, 11, TFT_GREEN, TFT_OLIVE);
      drawString(22, y + 2, labels[i], TFT_BLACK);
    }
    lastPos = sortMenuPos;
  }

  if (millis() - sortMenuTimer > 300) {
    if (pressnow == 5) { sortMenuTimer = millis(); sortMenuPos = (sortMenuPos + 1) % ITEMS; lastPos = -1; }
    if (pressnow == 1) { sortMenuTimer = millis(); sortMenuPos = (sortMenuPos - 1 + ITEMS) % ITEMS; lastPos = -1; }
    if (pressnow == 3) {
      sortMenuTimer = millis();
      sortObjects(sortMenuPos);
      sortMenuActive = false;
        sortMenuCooldown = true;
  lastpresstimer1  = millis();
      drawn = false; lastPos = -1;
    }
    if (pressnow == 2) {
      sortMenuTimer = millis();
      sortMenuActive = false;
      drawn = false; lastPos = -1;
        sortMenuCooldown = true;
  lastpresstimer1  = millis();
      flag13 = false;
      flag14 = false;
    }
  }
}
void K_File()
{
  const uint8_t NUM_OF_OBJECTS_IN_PAGE = 7;
  static int numOfObjects = 0;
  static int countOfPages = 1;
  static String prevPath = "";
if (pressnow == 1 && !sortMenuActive
    && listnow == 0 && currentPage == 0
    && numOfObjects > 0
    && explorer == 1
    && millis() - lastpresstimer1 > 500)
{
  lastpresstimer1 = millis();
  sortMenuActive  = true;
  sortMenuPos     = 0;
  sortMenuTimer   = millis();
  listnow         = 1;
  return;
}
if (sortMenuCooldown) {
  if (pressnow == 0) {
    sortMenuCooldown = false;
  } else {
    statusBar();
    yield();
    return;
  }
}
  if (sortMenuActive) {
  drawSortMenu();
  statusBar();
  yield();
  return;
}
  if (currentPath != prevPath)
  {
    Objects.clear();
    Object_types.clear();
    numOfObjects = 0;
    flag11 = false;
    flag12 = false;
    currentPage = 0;
    prevPath = currentPath;
  }

  if (lastPage != currentPage)
  {
    lastPage = currentPage;
    flag10 = 0;
    flag13 = 0;
  }
  if (!flag11)
  {
    File root = SD.open(currentPath);
    if (!root)
    {
      flag11 = true;
      return;
    }
    File file = root.openNextFile();
    while (file)
    {
      String fullName = String(file.name());
      String fileName = fullName;
      int lastSlash = fileName.lastIndexOf('/');
      if (lastSlash >= 0)
        fileName = fileName.substring(lastSlash + 1);
      if (fileName.length() > 0 && fileName[0] != '.')
      {
        Objects.push_back(fileName);
        Object_types.push_back(file.isDirectory() ? 'D' : 'F');
        numOfObjects++;
      }
      file = root.openNextFile();
      yield();
    }
    root.close();
    countOfPages = (numOfObjects + NUM_OF_OBJECTS_IN_PAGE - 1) / NUM_OF_OBJECTS_IN_PAGE;
    if (countOfPages < 1)
      countOfPages = 1;
    flag11 = true;
  }
  static String objectsInPage[NUM_OF_OBJECTS_IN_PAGE];
  if (!flag12)
  {
    for (int i = 0; i < NUM_OF_OBJECTS_IN_PAGE; i++)
    {
      objectsInPage[i] = "";
    }
    int startIdx = currentPage * NUM_OF_OBJECTS_IN_PAGE;
    for (int j = 0; j < NUM_OF_OBJECTS_IN_PAGE && (startIdx + j) < numOfObjects; j++)
    {
      objectsInPage[j] = Objects[startIdx + j];
      int nameLen = objectsInPage[j].length();
      if (nameLen > 20)
        nameLen = 20;
      if (j < 9)
        lengthOfString[j + 1] = nameLen;
    }
    flag12 = true;
  }
  if (listnow == 8)
  {
    if (currentPage + 1 < countOfPages)
    {
      currentPage++;
      flag13 = false;
      flag12 = false;
      flag14 = false;
      flag10 = false;
    }
    listnow = 1;
  }
  if (listnow == 0 && currentPage > 0)
  {
    currentPage--;
    flag12 = false;
    flag14 = false;
    flag10 = false;
    flag13 = false;
    listnow = 7;
  }
  if (listnow < 1)
    listnow = 1;
  int maxItems = NUM_OF_OBJECTS_IN_PAGE;
  int remainingItems = numOfObjects - currentPage * NUM_OF_OBJECTS_IN_PAGE;
  if (remainingItems < maxItems)
    maxItems = remainingItems;
  if (listnow > maxItems && maxItems > 0)
    listnow = maxItems;
  if (!flag13)
  {
    tft.fillScreen(TFT_WHITE);
    flag13 = true;
  }
  if (!flag14)
  {
    drawSelector();
    flag14 = true;
  }
  if (!flag10)
  {
    tft.fillRectHGradient(0, 0, TFT_HEIGHT, 14, 0x030E, 0x55BF);
    drawString(35, 3, "K-File", TFT_BLACK);
    tft.drawFastHLine(0, 14, TFT_HEIGHT, TFT_BLACK);
    String displayPath = currentPath;
    if (displayPath.length() > 28)
    {
      displayPath = "..." + displayPath.substring(displayPath.length() - 25);
    }
    tft.fillRect(0, 15, TFT_HEIGHT, 8, TFT_WHITE);
    int idx = currentPage * NUM_OF_OBJECTS_IN_PAGE + k;
    drawString(2, 15, displayPath, TFT_BLACK);
    tft.drawFastHLine(0, 22, TFT_HEIGHT, BLACK);
    for (int i = 0; i < NUM_OF_OBJECTS_IN_PAGE; i++)
    {
      int yPos = 23 + (11 * i);
      tft.drawRect(5, yPos, TFT_HEIGHT - 10, 11, TFT_BLACK);
    }
    for (int k = 0; k < NUM_OF_OBJECTS_IN_PAGE; k++)
    {
      if (objectsInPage[k].length() > 0)
      {
        String displayName = objectsInPage[k];
        int maxLen = 24;
        if (displayName.length() > maxLen)
        {
          displayName = displayName.substring(0, maxLen - 3) + "...";
        }
        drawString(13, 25 + (11 * k), displayName, TFT_BLACK);
      }
    }
    tft.drawRect(4, 115, 100, 9, TFT_DARKGREY);
    uint64_t used = SD.usedBytes();
    uint64_t total = SD.totalBytes();
    int widthPercent = 0;
    if (total > 0)
    {
      widthPercent = map(used, 0, total, 1, 98);
      if (widthPercent > 98)
        widthPercent = 99;
    }
    if (widthPercent > 0)
    {
      uint16_t color = TFT_GREEN;
      float ratio = (float)used / (float)total;
      if (ratio >= 0.85)
        color = TFT_RED;
      else if (ratio >= 0.65)
        color = TFT_ORANGE;
      tft.fillRect(5, 116, widthPercent, 7, color);
    }
    String sizeStr = String((float)used / 1073741824, 1) + "/" + String((float)total / 1073741824, 1) + "G";
    drawString(107, 115, sizeStr, TFT_BLACK, TFT_WHITE);
    flag10 = true;
  }
  statusBar();
  if (statusbarflag == 1)
  {
    tft.fillRect(0, TFT_WIDTH - 15, TFT_HEIGHT, 15, TFT_WHITE);
    statusbarflag = 0;
    flag10 = 0;
  }
  if (listBefore != listnow)
  {
    listBefore = listnow;
    flag10 = false;
    flag14 = false;
  }
  if (millis() - lastpresstimer1 > 500)
  {
    if (pressnow == 2 && flagpress == 0)
    {
      flagpress = 1;
      if (currentPath == "/")
      {
        ZeroFlags();
        currentPage = 0;
        numOfObjects = 0;
        std::vector<String>().swap(Objects);
        std::vector<char>().swap(Object_types);
        exitFunc();
      }
      else
      {
        int lastSlash = currentPath.lastIndexOf('/');
        if (lastSlash > 0)
        {
          currentPath = currentPath.substring(0, lastSlash);
        }
        else
        {
          currentPath = "/";
        }
        ZeroFlags();
        currentPage = 0;
        numOfObjects = 0;
        std::vector<String>().swap(Objects);
        std::vector<char>().swap(Object_types);
      }
    }
    if (pressnow == 3 && flagpress == 0)
    {
      flagpress = 1;
      String selectedPath = normalizePath(currentPath + "/" + Objects[listnow - 1 + (7 * currentPage)]);
      File file2 = SD.open(selectedPath);
      if (file2.isDirectory())
      {
        file2.close();
        currentPath = selectedPath;
        ZeroFlags();
        currentPage = 0;
        numOfObjects = 0;
        std::vector<String>().swap(Objects);
        std::vector<char>().swap(Object_types);
      }
      else
      {
        file2.close();
        ZeroFlags();
        currentPage = 0;
        numOfObjects = 0;
        std::vector<String>().swap(Objects);
        std::vector<char>().swap(Object_types);
        FileExec(selectedPath);
        exitFunc();
      }
    }
    if (pressnow == 4 && flagpress == 0)
    {
      flagpress = 1;
      explorer = 0;
    }
    while (explorer == 0)
    {
      static int position;
      static int last_position;
      static bool flag_fileinfo = false;
      joystick();
      if (position < 0)
        position = 0;
      if (position > 4)
        position = 4;
      if (!flag32)
      {
        last_position = 0;
        position = 0;
        flag32 = 1;
      }
      if (last_position != position)
      {
        flag16 = 0;
        tft.fillRect(23, 38 + (13 * last_position) - (2 * last_position), 93, 11, 0xCE79);
        last_position = position;
      }
      if (!flag15)
      {
        tft.fillRect(20, 30, TFT_HEIGHT * 0.75, TFT_WIDTH * 0.75, 0xCE79);
        tft.drawRect(20, 30, TFT_HEIGHT * 0.75, TFT_WIDTH * 0.75, BLACK);
        flag15 = 1;
      }
      if (!flag16)
      {
        tft.fillRectHGradient(23, 38 + (13 * position) - (2 * position), 93, 11, TFT_GREEN, TFT_OLIVE);
        drawString(25, 40, "Create folder", BLACK);
        drawString(25, 51, "Delete this", BLACK);
        drawString(25, 62, "Replace this", BLACK);
        drawString(25, 73, "Rename this", BLACK);
        drawString(25, 84, "Calculate CRC32", BLACK);
        String fullFilePath = normalizePath(currentPath + "/" + Objects[listnow - 1 + (7 * currentPage)]);
        File file = SD.open(fullFilePath);
        drawString(25, 95, "Size:" + String(file.size() / 1024) + "KB", BLACK);
        time_t lastwrite = file.getLastWrite();
        struct tm *timeinfo = localtime(&lastwrite);
        char buffer[64];
        strftime(buffer, sizeof(buffer), "%Y-%m-%d", timeinfo);
        drawString(25, 106, "Writed:" + String(buffer), BLACK);
        drawString(25, 117, "Directory:" + String(file.isDirectory() ? "yes" : "no"), BLACK);
        file.close();
        flag16 = 1;
        flag_fileinfo = true;
      }
      if (pressnow == 5 && millis() - lastpresstimer1 > 500)
      {
        lastpresstimer1 = millis();
        position++;
        flag16 = 0;
      }
      if (pressnow == 1 && millis() - lastpresstimer1 > 500)
      {
        lastpresstimer1 = millis();
        position--;
        flag16 = 0;
      }
      if (pressnow == 2 && millis() - lastpresstimer1 > 500)
      {
        lastpresstimer1 = millis();
        explorer = 1;
        ZeroFlags();
        currentPage = 0;
        numOfObjects = 0;
        std::vector<String>().swap(Objects);
        std::vector<char>().swap(Object_types);
      }
      if (pressnow == 3 && millis() - lastpresstimer1 > 500)
      {
        lastpresstimer1 = millis();
        int idx = listnow - 1 + (7 * currentPage);
        String fullFilePath1 = normalizePath(currentPath + "/" + Objects[listnow - 1 + (7 * currentPage)]);
        File file1 = SD.open(fullFilePath1);
        switch (position)
        {
        case 0:
          for (int i = 1; i <= 200; i++)
          {
            String folderName = "/NewFolder" + String(i);
            String fullPath = normalizePath(currentPath + "/NewFolder" + String(i));
            if (!SD.exists(fullPath))
            {
              if (SD.mkdir(fullPath))
              {
                textInStatusBar = "Folder created!";
                StatusBarTimer = millis();
                statusbarflag = 2;
                ZeroFlags();
                currentPage = 0;
                numOfObjects = 0;
                std::vector<String>().swap(Objects);
                std::vector<char>().swap(Object_types);
                explorer = 1;
                break;
              }
            }
          }
          break;
        case 1:
        {
          bool isDir = file1.isDirectory();
          file1.close();
          if (isDir)
          {
            if (SD.rmdir(fullFilePath1))
            {
              textInStatusBar = "dir was deleted!";
            }
            else
            {
              textInStatusBar = "failed to del dir! not empty?";
            }
          }
          else
          {
            if (SD.remove(fullFilePath1))
            {
              textInStatusBar = "file was deleted!";
            }
            else
            {
              textInStatusBar = "failed to del file!";
            }
          }
        }
          StatusBarTimer = millis();
          statusbarflag = 2;
          ZeroFlags();
          currentPage = 0;
          numOfObjects = 0;
          std::vector<String>().swap(Objects);
          std::vector<char>().swap(Object_types);
          explorer = 1;
          break;
        case 2:
          moveFile();
          ZeroFlags();
          statusbarflag = 2;
          currentPage = 0;
          numOfObjects = 0;
          std::vector<String>().swap(Objects);
          std::vector<char>().swap(Object_types);
          explorer = 1;
          break;
        case 3:
          {file1.close();
          keyboardActive = 1;
          String newName = keyboard("Name...");
          int indx = fullFilePath1.lastIndexOf("/");
          String renamedPath = fullFilePath1.substring(0, indx + 1) + newName;
          if (!SD.rename(fullFilePath1.c_str(), renamedPath.c_str()))
          {
            textInStatusBar = "failed to rename!";
            statusbarflag = 2;
            StatusBarTimer = millis();
            explorer = 1;
            ZeroFlags();
          }
          else
          {
            explorer = 1;
            ZeroFlags();
            statusbarflag = 2;
            textInStatusBar = "Obj. was renamed!";
            StatusBarTimer = millis();
          }
          currentPage = 0;
          numOfObjects = 0;
          std::vector<String>().swap(Objects);
          std::vector<char>().swap(Object_types);
          break;}
        case 4:
          String fullFilePath2 = normalizePath(currentPath + "/" + Objects[listnow - 1 + (7 * currentPage)]);
          uint8_t buffer[256];
          CRC32 crc;
          while (file1.available()) {
             size_t len = file1.read(buffer, sizeof(buffer));
             if (len == 0) break;
             crc.add(buffer, len);
             yield();
          }
          char result[9];
          snprintf(result, sizeof(result), "%08lX", (unsigned long)crc.calc());
          Dialog_message("CRC32 Result", String(result), 0);
          ZeroFlags();
          explorer = 1;
          file1.close();
        break;
        }
      }
    }
  }
  yield();
}
void statusBar()
{
  if (statusbarflag == 2 && millis() - StatusBarTimer < 5000)
  {
    tft.fillRectVGradient(0, TFT_WIDTH - 15, TFT_HEIGHT, 15, tft.color24to16(0x909090), tft.color24to16(0x323672));
    tft.drawRect(0, TFT_WIDTH - 15, TFT_HEIGHT, 15, TFT_BLACK);
    tft.drawCentreString(textInStatusBar, TFT_HEIGHT / 2, TFT_WIDTH - 13, 1);
  }
  if (millis() - StatusBarTimer >= 5000 && statusbarflag == 2)
  {
    statusbarflag = 1;
  }
}
// хотим что-то показать (2), оканчиваем показ (1), после очистки (0)
void moveFile()
{
  static String sourceName = "";
  static String destPath = "";
  if (move_step == 0)
  {
    sourceName = Objects[listnow - 1 + (7 * currentPage)];
    String fullSourcePath = normalizePath(currentPath + "/" + sourceName);
    File srcFile = SD.open(fullSourcePath);
    if (!srcFile)
    {
      textInStatusBar = "Cannot open file!";
      StatusBarTimer = millis();
      statusbarflag = 2;
      move_step = 0;
      return;
    }
    if (srcFile.isDirectory())
    {
      srcFile.close();
      textInStatusBar = "Cannot move folder!";
      StatusBarTimer = millis();
      statusbarflag = 2;
      move_step = 0;
      return;
    }
    srcFile.close();
    int result = Dialog_message("Move file", "Move '" + sourceName + "'?", 2, "Yes", "No");
    if (result == 1)
    {
      sourcePath = fullSourcePath;
      move_step = 1;
      targetPath = "/";
      target_listnow = 0;
      target_page = 0;
      flag11 = false;
    }
    else
    {
      move_step = 0;
    }
  }
  else if (move_step == 1)
  {
    const int ITEMS_PER_PAGE = 7;
    if (!flag11)
    {
      target_Objects.clear();
      target_Object_types.clear();
      target_numObjects = 0;
      File root = SD.open(targetPath);
      if (root)
      {
        File f = root.openNextFile();
        while (f)
        {
          String fn = String(f.name());
          if (fn.length() > 0 && fn[0] != '.')
          {
            target_Objects.push_back(fn);
            target_Object_types.push_back(f.isDirectory() ? 'D' : 'F');
            target_numObjects++;
          }
          f = root.openNextFile();
          yield();
        }
        root.close();
      }
      flag11 = true;
    }
    tft.fillScreen(TFT_WHITE);
    tft.drawString("Select destination folder", 30, 5);
    tft.drawString("Path: " + targetPath, 5, 20);
    tft.drawFastHLine(0, 30, TFT_HEIGHT, TFT_BLACK);
    int startIdx = target_page * ITEMS_PER_PAGE;
    for (int i = 0; i < ITEMS_PER_PAGE && (startIdx + i) < target_numObjects; i++)
    {
      int idx = startIdx + i;
      int yPos = 40 + (12 * i);
      if (idx == target_listnow)
      {
        tft.fillRect(5, yPos - 1, TFT_HEIGHT - 10, 12, TFT_BLUE);
      }
      String icon = (target_Object_types[idx] == 'D') ? "📁 " : "📄 ";
      tft.drawString(icon + target_Objects[idx], 8, yPos);
    }
    tft.drawString("UP/DOWN: Navigate", 5, TFT_WIDTH - 30);
    tft.drawString("OK: Select", 5, TFT_WIDTH - 20);
    tft.drawString("BACK: Cancel", 5, TFT_WIDTH - 10);
    opros();
    if (millis() - lastpresstimer1 > 300)
    {
      lastpresstimer1 = millis();
      if (pressnow == 1 && flagpress == 0)
      {
        flagpress = 1;
        if (target_listnow > 0)
        {
          target_listnow--;
          if (target_listnow < target_page * ITEMS_PER_PAGE)
          {
            target_page--;
          }
        }
        flag11 = false;
      }
      else if (pressnow == 5 && flagpress == 0)
      {
        flagpress = 1;
        if (target_listnow < target_numObjects - 1)
        {
          target_listnow++;
          if (target_listnow >= (target_page + 1) * ITEMS_PER_PAGE)
          {
            target_page++;
          }
        }
        flag11 = false;
      }
      else if (pressnow == 3 && flagpress == 0)
      {
        flagpress = 1;
        if (target_listnow < target_numObjects)
        {
          String selected = target_Objects[target_listnow];
          if (target_Object_types[target_listnow] == 'D')
          {
            if (selected == "..")
            {
              int lastSlash = targetPath.lastIndexOf('/');
              if (lastSlash > 0)
              {
                targetPath = targetPath.substring(0, lastSlash);
              }
              else
              {
                targetPath = "/";
              }
            }
            else
            {
              if (!targetPath.endsWith("/"))
                targetPath += "/";
              targetPath += selected;
            }
            target_listnow = 0;
            target_page = 0;
            flag11 = false;
          }
          else
          {
            textInStatusBar = "Select a folder, not file!";
            StatusBarTimer = millis();
            statusbarflag = 2;
            flag11 = false;
          }
        }
      }
      else if (pressnow == 2 && flagpress == 0)
      {
        flagpress = 1;
        move_step = 0;
        sourcePath = "";
        targetPath = "/";
        flag11 = false;
        explorer = 0;
        return;
      }
    }
    tft.drawRect(TFT_HEIGHT - 60, TFT_WIDTH - 25, 50, 20, TFT_BLACK);
    tft.drawString("MOVE", TFT_HEIGHT - 55, TFT_WIDTH - 23);
  }
  else if (move_step == 2)
  {
    String fileName = sourcePath.substring(sourcePath.lastIndexOf('/') + 1);
    destPath = targetPath + "/" + fileName;
    int result = Dialog_message("Confirm move",
                                "Move to:\n" + destPath + "\n\nConfirm?",
                                2, "Move", "Cancel");
    if (result == 1)
    {
      if (SD.rename(sourcePath, destPath))
      {
        textInStatusBar = "File moved successfully!";
        StatusBarTimer = millis();
        statusbarflag = 2;
      }
      else
      {
        textInStatusBar = "Failed to move file!";
        StatusBarTimer = millis();
        statusbarflag = 2;
      }
    }
    move_step = 0;
    sourcePath = "";
    targetPath = "/";
    flag11 = false;
    explorer = 0;
  }
}
String keyboard(String hintText, String srcText)
{
  static String text = srcText;
  static String lastText;
  static int selectorX = 0;
  static int selectorY = 0;
  static uint8_t preset = 0;
  static bool shift = false;
  while (keyboardActive == 1)
  {
    yield();
    opros();
    if (selectorX > 9)
      selectorX = 9;
    if (selectorX < 0)
      selectorX = 0;
    if (selectorY > 4)
      selectorY = 4;
    if (selectorY < 0)
      selectorY = 0;
    if (!flag33)
    {
      text = srcText;
      tft.fillScreen(tft.color24to16(0xDED35C));
      flag33 = true;
    }
    if (!flag34)
    {
      tft.fillRoundRect(5, 5, TFT_HEIGHT - 5, 16, 5, tft.color24to16(0xdadada));
      tft.drawRoundRect(5, 5, TFT_HEIGHT - 5, 16, 5, TFT_BLACK);
      if (hintText != "" && text == "")
      {
        drawString(9, 9, hintText, TFT_DARKGREY);
      }
      else if (text != "")
      {
        if (text.length() > 25)
        {
          drawString(9, 9, text.substring(text.length() - 25, text.length() - 1), BLACK);
        }
        else
        {
          drawString(9, 9, text, BLACK);
        }
      }
      flag34 = true;
    }
    if (!flag35)
    {
      for (int y = 0; y < 5; y++)
      {
        for (int x = 0; x < 10; x++)
        {
          int btnX = 5 + (16 * x);
          int btnY = 23 + (22 * y);
          tft.fillRect(btnX, btnY, 10, 12, TFT_WHITE);
          tft.drawRect(btnX, btnY, 10, 12, TFT_BLACK);
          if (x == selectorX && y == selectorY)
          {
            tft.fillRect(btnX, btnY, 10, 12, TFT_GREEN);
          }
          String symbol;
          switch (preset)
          {
          case 0:
            symbol = symb[y][x];
            break;
          case 1:
            symbol = shiftSymb[y][x];
            break;
          case 2:
            symbol = spec_symb[y][x];
            break;
          default:
            symbol = symb[y][x];
            break;
          }
          drawString(btnX + 2, btnY + 2, symbol, TFT_BLACK);
        }
      }
      flag35 = true;
    }
    if (millis() - lastpresstimer1 > 200)
    {
      bool needRedraw = false;
      if (pressnow == 2 && flagpress == 0)
      {
        flagpress = 1;
        selectorX--;
        needRedraw = true;
        lastpresstimer1 = millis();
      }
      else if (pressnow == 4 && flagpress == 0)
      {
        flagpress = 1;
        selectorX++;
        needRedraw = true;
        lastpresstimer1 = millis();
      }
      else if (pressnow == 1)
      {
        selectorY--;
        needRedraw = true;
        lastpresstimer1 = millis();
      }
      else if (pressnow == 5)
      {
        selectorY++;
        needRedraw = true;
        lastpresstimer1 = millis();
      }
      else if (pressnow == 3 && flagpress == 0)
      {
        flagpress = 1;
        lastpresstimer1 = millis();
        String appendedChar = "";
        switch (preset)
        {
        case 0:
          appendedChar = symb[selectorY][selectorX];
          if (appendedChar == "SP")
            appendedChar = " ";
          if (appendedChar == "^")
          {
            preset = 1;
            appendedChar = "";
            needRedraw = true;
          }
          if (appendedChar == "<-")
          {
            if (text.length() > 0)
            {
              text = text.substring(0, text.length() - 1);
            }
            appendedChar = "";
            needRedraw = true;
          }
          if (appendedChar == "←")
          {
            appendedChar = "\n";
          }
          if (appendedChar == "#!")
          {
            preset = 2;
            appendedChar = "";
            needRedraw = true;
          }
          break;
        case 1:
          appendedChar = shiftSymb[selectorY][selectorX];
          if (appendedChar == "SP")
            appendedChar = " ";
          if (appendedChar == "^")
          {
            preset = 0;
            shift = 0;
            appendedChar = "";
            needRedraw = true;
          }
          if (appendedChar == "#!")
          {
            preset = 2;
            appendedChar = "";
          }
          if (appendedChar == "<-")
          {
            if (text.length() > 0)
            {
              text = text.substring(0, text.length() - 1);
            }
            appendedChar = "";
            needRedraw = true;
          }
          if (appendedChar == "←")
          {
            appendedChar = "\n";
          }
          break;
        case 2:
          appendedChar = spec_symb[selectorY][selectorX];
          if (appendedChar == "SP")
            appendedChar = " ";
          if (appendedChar == "<-")
          {
            if (text.length() > 0)
            {
              text = text.substring(0, text.length() - 1);
            }
            appendedChar = "";
            needRedraw = true;
          }
          if (appendedChar == "ABC")
          {
            preset = 0;
            appendedChar = "";
            needRedraw = true;
          }
          if (appendedChar == "←")
          {
            appendedChar = "\n";
          }
          break;
        }
        if (appendedChar != "")
        {
          text += appendedChar;
          needRedraw = true;
        }
        if (text.endsWith("\n"))
        {
          text = text.substring(0, text.length() - 1);
          keyboardActive = 0;
          flag33 = false;
          flag34 = false;
          flag35 = false;
          selectorX = 0;
          selectorY = 0;
          preset = 0;
          return text;
        }
      }
      if (needRedraw)
      {
        flag34 = false;
        flag35 = false;
      }
    }
    if (lastText != text)
    {
      lastText = text;
      flag34 = false;
    }
  }
  selectorX = 0;
  selectorY = 0;
  return text;

}
void anim()
{
  if (selectorfunc == 0)
  {
    if (DEUI == 1)
    {
      if (millis() - anim_delay >= 300)
      {
        anim_delay = millis();
        if (animflag == 0)
        {
          drawJpeg("/ESP_EPTD/EPTD_SPRITES/Helpy/anim1/menu1.jpg", 103, 30);
          tft.fillRect(103, 98, 45, 12, BLACK);
          tft.drawRect(103, 30, 45, 69, BLACK);
          drawString(110, 100, "Helpy", WHITE);
        }
        if (animflag == 1)
        {
          drawJpeg("/ESP_EPTD/EPTD_SPRITES/Helpy/anim1/menu2.jpg", 103, 30);
          tft.fillRect(103, 98, 45, 12, BLACK);
          tft.drawRect(103, 30, 45, 69, BLACK);
          drawString(110, 100, "Helpy", WHITE);
        }
        if (animflag == 2)
        {
          drawJpeg("/ESP_EPTD/EPTD_SPRITES/Helpy/anim1/menu3.jpg", 103, 30);
          tft.fillRect(103, 98, 45, 12, BLACK);
          tft.drawRect(103, 30, 45, 69, BLACK);
          drawString(110, 100, "Helpy", WHITE);
        }
        if (animflag == 3)
        {
          drawJpeg("/ESP_EPTD/EPTD_SPRITES/Helpy/anim1/menu2.jpg", 103, 30);
          tft.fillRect(103, 98, 45, 12, BLACK);
          tft.drawRect(103, 30, 45, 69, BLACK);
          drawString(110, 100, "Helpy", WHITE);
        }
        animflag++;
        if (animflag == 4)
        {
          animflag = 0;
        }
      }
    }
    if (DEUI == 0)
    {
      if (millis() - anim_delay >= 300)
      {
        anim_delay = millis();
        if (animflag == 0)
        {
          drawJpeg("/ESP_EPTD/EPTD_SPRITES/Helpy/anim1/menu1.jpg", 90, 35);
        }
        if (animflag == 1)
        {
          drawJpeg("/ESP_EPTD/EPTD_SPRITES/Helpy/anim1/menu2.jpg", 90, 35);
        }
        if (animflag == 2)
        {
          drawJpeg("/ESP_EPTD/EPTD_SPRITES/Helpy/anim1/menu3.jpg", 90, 35);
        }
        if (animflag == 3)
        {
          drawJpeg("/ESP_EPTD/EPTD_SPRITES/Helpy/anim1/menu2.jpg", 90, 35);
        }
        animflag++;
        if (animflag == 4)
        {
          animflag = 0;
        }
      }
    }
  }
  if (selectorfunc == 1)
  {
  }
  if (selectorfunc == 2)
  {
    if (millis() - anim_delay >= 600)
    {
      anim_delay = millis();
      if (animflag == 0)
      {
        drawJpeg("/ESP_EPTD/EPTD_SPRITES/Helpy/anim2/1.jpg", 98, 45);
      }
      if (animflag == 1)
      {
        drawJpeg("/ESP_EPTD/EPTD_SPRITES/Helpy/anim2/2.jpg", 98, 45);
      }
      animflag = !animflag;
    }
  }
  if (selectorfunc == 3)
  {
  }
  if (selectorfunc == 4)
  {
  }
}
void drawSelector()
{
  uint16_t startY, width, height;
  uint8_t targetX = 6 + lengthOfString[listnow] * 6;
  if (listnow == 0)
  {
    startY = 11;
  }
  uint8_t targetY = startY + (8 * listnow) + (2 * listnow);
  if (exitflag == 1)
  {
    width = 28;
    height = 12;
    targetX = 30;
    targetY = 110;
  }
  else
  {
    startY = 11;
  }
  if (listnow > 0 && exitflag == 0)
  {
    targetY = 22 + (listnow - 1) * 11;
  }
  if (targetX > xCurrent)
  {
    xStep = (targetX - xCurrent) / 10;
    xFlag = 1;
  }
  else if (targetX < xCurrent)
  {
    xStep = (xCurrent - targetX) / 10;
    xFlag = -1;
  }
  if (targetY > yCurrent)
  {
    yStep = (targetY - yCurrent) / 10;
    yFlag = 1;
  }
  else if (targetY < yCurrent)
  {
    yStep = (yCurrent - targetY) / 10;
    yFlag = -1;
  }
  for (int j = 0; j < 10; j++)
  {
    if (xCurrent != targetX)
    {
      if (xCurrent < targetX)
      {
        xCurrent += xStep;
      }
      else
      {
        xCurrent -= xStep;
      }
    }
    if (yCurrent != targetY)
    {
      if (yCurrent < targetY)
      {
        yCurrent += yStep;
      }
      else
      {
        yCurrent -= yStep;
      }
    }
    switch (selectorfunc)
    {
    case 0:
      repairColor = 0xF3EC;
      break;
    case 1:
      repairColor = 0xB8F7;
      break;
    case 2:
      repairColor = 0x4D27;
      break;
    case 3:
      repairColor = TFT_WHITE;
      break;
    case 11:
      repairColor = 0x343C;
      break;
    case 15:
      repairColor = TFT_BLUE;
      break;
    case 10:
      repairColor = TFT_PINK;
      break;
    case 16:
      repairColor = TFT_RED;
      break;
    case 17:
      repairColor = TFT_DARKCYAN;
      break;
    case 18:
      repairColor = TFT_OLIVE;
      break;
    case 19:
      repairColor = TFT_DARKGREY;
      break;
    case 20:
      repairColor = TFT_GOLD;
      break;
    }
    if (xFlag == 1 && yFlag == 1)
    {
      tft.fillRect(10, yCurrent - yStep, xCurrent - xStep, 12, repairColor);
    }
    else if (xFlag == 1 && yFlag == -1)
    {
      tft.fillRect(10, yCurrent + yStep, xCurrent - xStep, 12, repairColor);
    }
    else if (xFlag == -1 && yFlag == 1)
    {
      tft.fillRect(10, yCurrent - yStep, xCurrent + xStep, 12, repairColor);
    }
    else if (xFlag == -1 && yFlag == -1)
    {
      tft.fillRect(10, yCurrent + yStep, xCurrent + xStep, 12, repairColor);
    }
    if (j == 9)
    {
      if (yCurrent != targetY)
      {
        yCurrent = targetY;
      }
      if (xCurrent != targetX)
      {
        xCurrent = targetX;
      }
    }
    tft.fillRoundRect(10, yCurrent, xCurrent, 12, 5, 0x07E1);
    vTaskDelay(25);
  }
}
void battery_voltage()
{
  int adcValue = analogRead(batteryPin);
  voltageRead = float(adcValue / 4095.0) * 3.3;
  // (R1+R2)/R2 = 30/20 = 1.5
  batteryVoltage = (float)voltageRead * (float)(((R1 + R2) / R2) * k);
  strbatteryVoltage = String(batteryVoltage, 3);
}
void opros()
{
  SDcardType = SD.cardType();
  SDcardSize = SD.cardSize();
  now = rtc.now();
  date_and_time();
  joystick();
  battery_voltage();
  if (OPS_FLAG) {
    OPWD.handleClient();
  }
  if (pressnow == 0)
  {
    flagpress = 0;
  }

  if (pressnow == 5 && flagpress == 0 /* && millis() - lastpress > 400*/)
  {
    flagpress = 1;
    lastpress = millis();
    listnow += 1;
  }
  else if (pressnow == 1 && flagpress == 0 /* && millis() - lastpress > 400*/)
  {
    flagpress = 1;
    lastpress = millis();
    listnow -= 1;
  }
  if (listnow <= 0)
  {
    listnow = 0;
  }
  else if (listnow > 9)
  {
    listnow = 0;
  }
}
void soundHandler(String name)
{
  if (isPlaying == 1)
  {
    soundName += name;
  }
  else
  {
    soundName = "";
  }
}
String formatTime(int hours, int minutes)
{
  return (hours < 10 ? "0" : "") + String(hours) + ":" + (minutes < 10 ? "0" : "") + String(minutes);
}
String formatTimeWithSeconds(int hours, int minutes, int seconds)
{
  return (hours < 10 ? "0" : "") + String(hours) + ":" + (minutes < 10 ? "0" : "") + String(minutes) + ":" + (seconds < 10 ? "0" : "") + String(seconds);
}
void date_and_time()
{
  ttime = "";
  date = "";
  auto year = now.year();
  auto month = now.month();
  auto day = now.day();
  auto hour = now.hour();
  auto minute = now.minute();
  auto second = now.second();
  ttime += hour;
  ttime += " : ";
  ttime += minute;
  // ttime += " : ";
  // ttime += second;
  date += day;
  date += "/";
  date += month;
  date += "/";
  date += year;
}
void joystick()
{
  uint16_t analogsignal = analogRead(pinjoystick);
  if (analogsignal > 1280 && analogsignal < 1580)
  {
    lastpress = millis();
    pressnow = 1;
    //lastpresstimer1 = millis();
  }
  else if (analogsignal > 1600 && analogsignal < 2000)
  {
    lastpress = millis();
    pressnow = 2;
    //lastpresstimer1 = millis();
  }
  else if (analogsignal > 1000 && analogsignal < 1270)
  {
    pressnow = 3;
    lastpress = millis();
    //lastpresstimer1 = millis();
  }
  else if (analogsignal > 3200 && analogsignal < 5000)
  {
    pressnow = 4;
    lastpress = millis();
    //lastpresstimer1 = millis();
  }
  else if (analogsignal > 2200 && analogsignal < 2800)
  {
    pressnow = 5;
    lastpress = millis();
    //lastpresstimer1 = millis();
  }
  else
  {
    flagpress = 0;
    pressnow = 0;
  }
}
bool tft_output(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t *bitmap)
{
  if (y >= tft.height())
    return 0;
  tft.pushImage(x, y, w, h, bitmap);
  return 1;
}
void drawJpeg(const char *filename, int x, int y)
{
  File f = SD.open(filename);
  if (f)
  {
    TJpgDec.drawSdJpg(x, y, filename);
    f.close();
  }
}
