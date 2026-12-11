#include "webserver.h"
#include "flash_memory.h"
#include <ArduinoJson.h>

extern Flash flashMemory;

GadgetWebServer gadgetServer;

// Static callback wrapper for WebSocket events
static GadgetWebServer* _instance = nullptr;
void wsEventCallback(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
    if (_instance) _instance->onWebSocketEvent(num, type, payload, length);
}

GadgetWebServer::GadgetWebServer() : _httpServer(80), _wsServer(81), _running(false), 
    _scanState(SCAN_IDLE), _webAction(ACTION_NONE), _webActionRequested(false),
    _compareAllMatched(false), _compareTotalStored(0), _compareTotalScanned(0),
    _compareMatchedCount(0), _compareMissingCount(0), _compareExtraCount(0) {
    _instance = this;
}

void GadgetWebServer::begin() {
    _httpServer.begin();
    _wsServer.begin();
    _wsServer.onEvent(wsEventCallback);
    _running = true;
    
    Serial.println("[WebServer] HTTP on port 80, WebSocket on port 81");
    Serial.printf("[WebServer] http://%s\n", WiFi.localIP().toString().c_str());
}

void GadgetWebServer::handleClient() {
    if (!_running) return;
    
    // Handle WebSocket
    _wsServer.loop();
    
    // Handle HTTP
    WiFiClient client = _httpServer.available();
    if (client) {
        handleHttpClient(client);
    }
}

void GadgetWebServer::onWebSocketEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
    switch (type) {
        case WStype_CONNECTED: {
            Serial.printf("[WS] Client #%u connected\n", num);
            String status = getScanStatusJSON();
            _wsServer.sendTXT(num, status);
            break;
        }
            
        case WStype_DISCONNECTED:
            Serial.printf("[WS] Client #%u disconnected\n", num);
            break;
            
        case WStype_TEXT: {
            String msg = String((char*)payload);
            DynamicJsonDocument doc(256);
            if (deserializeJson(doc, msg) == DeserializationError::Ok) {
                String cmd = doc["cmd"] | "";
                
                if (cmd == "addUser") {
                    _webScanUserName = doc["userName"] | "";
                    _webAction = ACTION_ADD_USER;
                    _webActionRequested = true;
                    _scanState = SCAN_WAITING_USER;
                    _scanMessage = "Waiting for user tag...";
                    clearScanData();
                    broadcastScanStatus();
                } else if (cmd == "scanUser") {
                    _webAction = ACTION_SCAN_USER;
                    _webActionRequested = true;
                    _scanState = SCAN_WAITING_USER;
                    _scanMessage = "Waiting for user tag...";
                    clearScanData();
                    broadcastScanStatus();
                }
            }
            break;
        }
        default:
            break;
    }
}

String GadgetWebServer::getIPAddress() { return WiFi.localIP().toString(); }
bool GadgetWebServer::isRunning() { return _running; }

void GadgetWebServer::setScanState(ScanState state, const String& message) {
    _scanState = state;
    _scanMessage = message;
    broadcastScanStatus();
}

void GadgetWebServer::setScannedUserTag(const String& tag) {
    _scannedUserTag = tag;
    broadcastScanStatus();
}

void GadgetWebServer::addScannedAccessory(const String& id, const String& type, const String& name) {
    ScannedItem item = {id, type, name};
    _scannedAccessories.push_back(item);
    broadcastScanStatus();
}

void GadgetWebServer::clearScanData() {
    _scannedUserTag = "";
    _scannedAccessories.clear();
    _compareAllMatched = false;
    _compareTotalStored = 0;
    _compareTotalScanned = 0;
    _compareMatchedCount = 0;
    _compareMissingCount = 0;
    _compareExtraCount = 0;
}

ScanState GadgetWebServer::getScanState() { return _scanState; }
bool GadgetWebServer::isWebActionRequested() { return _webActionRequested; }
void GadgetWebServer::clearWebActionRequest() { _webActionRequested = false; }
WebAction GadgetWebServer::getWebAction() { return _webAction; }
String GadgetWebServer::getWebScanUserName() { return _webScanUserName; }

void GadgetWebServer::setCompareResult(bool allMatched, int totalStored, int totalScanned, 
                                        int matchedCount, int missingCount, int extraCount) {
    _compareAllMatched = allMatched;
    _compareTotalStored = totalStored;
    _compareTotalScanned = totalScanned;
    _compareMatchedCount = matchedCount;
    _compareMissingCount = missingCount;
    _compareExtraCount = extraCount;
}

void GadgetWebServer::broadcastScanStatus() {
    String status = getScanStatusJSON();
    _wsServer.broadcastTXT(status);
}

String GadgetWebServer::getPostBody(WiFiClient& client, int contentLength) {
    String body = "";
    unsigned long timeout = millis() + 3000;
    while (body.length() < contentLength && millis() < timeout) {
        if (client.available()) body += (char)client.read();
    }
    return body;
}

void GadgetWebServer::handleHttpClient(WiFiClient& client) {
    String headers = "";
    unsigned long timeout = millis() + 3000;
    
    while (client.connected() && millis() < timeout) {
        if (client.available()) {
            char c = client.read();
            headers += c;
            if (headers.endsWith("\r\n\r\n")) break;
        }
    }
    
    int s1 = headers.indexOf(' ');
    int s2 = headers.indexOf(' ', s1 + 1);
    String method = headers.substring(0, s1);
    String path = headers.substring(s1 + 1, s2);
    
    // Get content length
    int cl = 0;
    int clIdx = headers.indexOf("Content-Length:");
    if (clIdx == -1) clIdx = headers.indexOf("content-length:");
    if (clIdx != -1) {
        int endIdx = headers.indexOf("\r\n", clIdx);
        cl = headers.substring(clIdx + 15, endIdx).toInt();
    }
    
    String response;
    String contentType = "text/html";
    int status = 200;
    
    if (method == "GET") {
        if (path == "/" || path.startsWith("/?")) {
            response = getIndexHTML();
        } else if (path == "/api/users") {
            contentType = "application/json";
            response = getUsersJSON();
        } else if (path.startsWith("/api/accessories")) {
            contentType = "application/json";
            int idx = path.indexOf("user_id=");
            if (idx != -1) {
                String uid = path.substring(idx + 8);
                int amp = uid.indexOf('&');
                if (amp != -1) uid = uid.substring(0, amp);
                // URL decode
                uid.replace("%20", " ");
                response = getAccessoriesJSON(uid);
            } else {
                response = "{\"error\":\"user_id required\"}";
            }
        } else {
            status = 404;
            response = "Not Found";
        }
    } else if (method == "POST") {
        String body = getPostBody(client, cl);
        
        auto getParam = [&body](const String& name) -> String {
            int idx = body.indexOf(name + "=");
            if (idx == -1) return "";
            String val = body.substring(idx + name.length() + 1);
            int amp = val.indexOf('&');
            if (amp != -1) val = val.substring(0, amp);
            val.replace("+", " ");
            val.replace("%20", " ");
            return val;
        };
        
        contentType = "application/json";
        
        if (path == "/api/user/rename") {
            String uid = getParam("user_id");
            String name = getParam("name");
            if (uid.length() > 0 && flashMemory.updateUserName(uid, name)) {
                response = "{\"success\":true}";
            } else {
                response = "{\"success\":false}";
            }
        } else if (path == "/api/user/delete") {
            String uid = getParam("user_id");
            if (uid.length() > 0 && flashMemory.deleteUser(uid)) {
                response = "{\"success\":true}";
            } else {
                response = "{\"success\":false}";
            }
        } else {
            status = 404;
            response = "{\"error\":\"not found\"}";
        }
    }
    
    client.printf("HTTP/1.1 %d OK\r\n", status);
    client.println("Content-Type: " + contentType);
    client.println("Access-Control-Allow-Origin: *");
    client.println("Connection: close");
    client.println();
    client.print(response);
    delay(5);
    client.stop();
}

String GadgetWebServer::getUsersJSON() {
    std::vector<String> ids = flashMemory.listUsers();
    DynamicJsonDocument doc(4096);
    JsonArray arr = doc.to<JsonArray>();
    
    for (const auto& id : ids) {
        UserData u = flashMemory.loadUser(id);
        JsonObject o = arr.createNestedObject();
        o["user_tag_id"] = id;
        o["user_name"] = u.userName;
        o["accessory_count"] = u.accessories.size();
    }
    
    String r;
    serializeJson(doc, r);
    return r;
}

String GadgetWebServer::getAccessoriesJSON(const String& uid) {
    UserData u = flashMemory.loadUser(uid);
    if (u.userTagId.length() == 0) return "{\"error\":\"not found\"}";
    
    DynamicJsonDocument doc(4096);
    JsonArray arr = doc.to<JsonArray>();
    
    for (const auto& a : u.accessories) {
        JsonObject o = arr.createNestedObject();
        o["accessory_id"] = a.id;
        o["category"] = a.type;
        o["ble_type"] = a.name.length() > 0 ? a.name : "-";
        o["phone_type"] = a.manufacturer.length() > 0 ? a.manufacturer : "-";
    }
    
    String r;
    serializeJson(doc, r);
    return r;
}

String GadgetWebServer::getScanStatusJSON() {
    DynamicJsonDocument doc(2048);
    doc["state"] = (int)_scanState;
    doc["action"] = (int)_webAction;
    doc["message"] = _scanMessage;
    doc["user_tag"] = _scannedUserTag;
    doc["all_matched"] = _compareAllMatched;
    doc["matched_count"] = _compareMatchedCount;
    doc["missing_count"] = _compareMissingCount;
    doc["extra_count"] = _compareExtraCount;
    
    JsonArray acc = doc.createNestedArray("accessories");
    for (const auto& a : _scannedAccessories) {
        JsonObject o = acc.createNestedObject();
        o["id"] = a.id;
        o["type"] = a.type;
        o["name"] = a.name;
    }
    
    String r;
    serializeJson(doc, r);
    return r;
}

String GadgetWebServer::getIndexHTML() {
    return R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
    <title>Gadget Tracker</title>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <link rel="stylesheet" href="https://cdnjs.cloudflare.com/ajax/libs/font-awesome/6.5.1/css/all.min.css">
    <style>
        *{box-sizing:border-box;margin:0;padding:0}
        body{font-family:-apple-system,BlinkMacSystemFont,sans-serif;background:#f0f2f5;min-height:100vh}
        .hdr{background:linear-gradient(135deg,#8B3A84,#6B2D65);color:#fff;padding:14px 20px;display:flex;align-items:center;justify-content:center;gap:10px}
        .hdr i{font-size:22px}.hdr h1{font-size:18px}
        .ws{position:fixed;top:8px;right:8px;padding:4px 10px;border-radius:12px;font-size:10px;font-weight:600;display:flex;align-items:center;gap:4px;z-index:99}
        .ws.on{background:#d4edda;color:#155724}.ws.off{background:#f8d7da;color:#721c24}
        .ws .d{width:6px;height:6px;border-radius:50%}.ws.on .d{background:#28a745}.ws.off .d{background:#dc3545}
        .container{max-width:900px;margin:0 auto;padding:16px}
        .tabs{display:flex;gap:8px;margin-bottom:16px}
        .tab{flex:1;padding:14px 10px;border:none;border-radius:12px;background:#fff;cursor:pointer;font-size:13px;font-weight:600;display:flex;flex-direction:column;align-items:center;gap:6px;box-shadow:0 2px 6px rgba(0,0,0,.05);transition:.2s}
        .tab:hover{transform:translateY(-2px)}.tab.active{background:linear-gradient(135deg,#8B3A84,#6B2D65);color:#fff}
        .tab i{font-size:22px}.tab.active i{color:#fff}.tab:not(.active) i{color:#8B3A84}
        .panel{display:none}.panel.active{display:block}
        .card{background:#fff;border-radius:14px;box-shadow:0 2px 10px rgba(0,0,0,.05);padding:20px;margin-bottom:14px}
        .card-hdr{display:flex;align-items:center;gap:8px;margin-bottom:14px}.card-hdr i{font-size:18px;color:#C9A227}.card-hdr h2{font-size:16px;color:#333}
        .form-grp{margin-bottom:14px}.form-grp label{display:block;font-size:12px;color:#666;margin-bottom:5px;font-weight:500}
        .form-grp input{width:100%;padding:10px 12px;border:2px solid #e0e0e0;border-radius:8px;font-size:13px;outline:none}
        .form-grp input:focus{border-color:#8B3A84}
        .btn-act{width:100%;padding:12px;border:none;border-radius:10px;font-size:14px;font-weight:600;cursor:pointer;display:flex;align-items:center;justify-content:center;gap:8px}
        .btn-add{background:linear-gradient(135deg,#4CAF50,#388E3C);color:#fff}
        .btn-scan{background:linear-gradient(135deg,#2196F3,#1976D2);color:#fff}
        .btn-act:hover{opacity:.9}.btn-act:disabled{opacity:.5;cursor:not-allowed}
        .status{padding:16px;border-radius:10px;margin-top:14px;text-align:center;display:none}
        .status.active{display:block}.status.wait{background:#fff8e1;border:2px solid #ffcc02}
        .status.ok{background:#e8f5e9;border:2px solid #4caf50}.status.err{background:#ffebee;border:2px solid #f44336}
        .status i{font-size:30px;margin-bottom:8px}.status.wait i{color:#ff9800}.status.ok i{color:#4caf50}.status.err i{color:#f44336}
        .status .msg{font-size:14px;font-weight:600;margin-bottom:6px}
        .status-items{text-align:left;margin-top:10px}.status-item{padding:6px 10px;background:rgba(255,255,255,.8);border-radius:6px;margin:3px 0;font-size:12px}
        .pulse{animation:pulse 1.5s infinite}@keyframes pulse{0%,100%{opacity:1}50%{opacity:.4}}
        .cmp-grid{display:grid;grid-template-columns:repeat(3,1fr);gap:10px;margin:12px 0}
        .cmp-stat{padding:10px;border-radius:8px;text-align:center}
        .cmp-stat.m{background:#e8f5e9}.cmp-stat.x{background:#ffebee}.cmp-stat.e{background:#fff3e0}
        .cmp-stat .n{font-size:24px;font-weight:700}.cmp-stat.m .n{color:#2e7d32}.cmp-stat.x .n{color:#c62828}.cmp-stat.e .n{color:#ef6c00}
        .cmp-stat .l{font-size:10px;text-transform:uppercase;color:#666}
        table{width:100%;border-collapse:collapse}
        th{padding:10px;text-align:left;background:#8B3A84;color:#fff;font-size:11px;font-weight:600}
        th:first-child{border-radius:6px 0 0 6px}th:last-child{border-radius:0 6px 6px 0}
        td{padding:10px;border-bottom:1px solid #f0f0f0;font-size:12px}
        tbody tr:hover{background:#faf0f9}
        .user-cell{display:flex;align-items:center;gap:8px}
        .av{width:32px;height:32px;border-radius:8px;background:linear-gradient(135deg,#8B3A84,#6B2D65);display:flex;align-items:center;justify-content:center;color:#fff;font-weight:600;font-size:11px}
        .btn-s{padding:5px 8px;border:none;border-radius:5px;font-size:10px;cursor:pointer;margin:1px}
        .btn-v{background:#fdf6e3;color:#C9A227}.btn-e{background:#e8f5e9;color:#4caf50}.btn-d{background:#ffebee;color:#f44336}
        .btn-s:hover{opacity:.8}
        .empty{text-align:center;padding:30px;color:#999}.empty i{font-size:36px;margin-bottom:8px;color:#ddd}
        .hidden{display:none}
        .back{display:inline-flex;align-items:center;gap:5px;padding:8px 14px;border:2px solid #8B3A84;border-radius:6px;background:#fff;color:#8B3A84;font-size:12px;font-weight:600;cursor:pointer;margin-bottom:12px}
        .back:hover{background:#8B3A84;color:#fff}
        .u-hdr{display:flex;align-items:center;gap:14px;padding:14px;background:linear-gradient(135deg,#8B3A8410,#6B2D6510);border-radius:10px;margin-bottom:16px}
        .u-hdr .av{width:44px;height:44px;font-size:16px}.u-hdr h3{font-size:16px;color:#333}.u-hdr p{font-size:11px;color:#C9A227;font-weight:500}
        .sec-t{display:flex;align-items:center;gap:6px;margin:16px 0 10px}.sec-t i{color:#8B3A84}.sec-t h4{font-size:13px;color:#333}
        .name-ed{padding:5px 8px;border:2px solid #8B3A84;border-radius:5px;font-size:11px;width:90px}
    </style>
</head>
<body>
<div class="ws off" id="ws"><span class="d"></span><span id="wt">Offline</span></div>
<div class="hdr"><i class="fas fa-satellite-dish"></i><h1>Gadget Tracker</h1></div>
<div class="container">
    <div class="tabs">
        <button class="tab active" onclick="showP('add')" id="tAdd"><i class="fas fa-user-plus"></i><span>Add User</span></button>
        <button class="tab" onclick="showP('scan')" id="tScan"><i class="fas fa-search"></i><span>Scan User</span></button>
        <button class="tab" onclick="showP('view')" id="tView"><i class="fas fa-table"></i><span>View All</span></button>
    </div>
    <div class="panel active" id="pAdd">
        <div class="card">
            <div class="card-hdr"><i class="fas fa-user-plus"></i><h2>Add New User</h2></div>
            <div class="form-grp"><label>User Name (Optional)</label><input type="text" id="addName" placeholder="Enter name"></div>
            <button class="btn-act btn-add" onclick="addUser()" id="btnAdd"><i class="fas fa-plus-circle"></i>Start Adding</button>
            <div class="status" id="addSt"><i class="fas fa-broadcast-tower pulse"></i><div class="msg" id="addMsg">Waiting...</div><div class="status-items" id="addItems"></div></div>
        </div>
    </div>
    <div class="panel" id="pScan">
        <div class="card">
            <div class="card-hdr"><i class="fas fa-search-location"></i><h2>Scan Existing User</h2></div>
            <p style="color:#666;font-size:12px;margin-bottom:12px">Scan a user to check if all accessories are present.</p>
            <button class="btn-act btn-scan" onclick="scanUser()" id="btnScan"><i class="fas fa-qrcode"></i>Start Scanning</button>
            <div class="status" id="scanSt"><i class="fas fa-broadcast-tower pulse"></i><div class="msg" id="scanMsg">Waiting...</div>
                <div class="cmp-grid hidden" id="cmpGrid"><div class="cmp-stat m"><div class="n" id="cM">0</div><div class="l">Matched</div></div><div class="cmp-stat x"><div class="n" id="cX">0</div><div class="l">Missing</div></div><div class="cmp-stat e"><div class="n" id="cE">0</div><div class="l">Extra</div></div></div>
                <div class="status-items" id="scanItems"></div>
            </div>
        </div>
    </div>
    <div class="panel" id="pView">
        <div id="listV">
            <div class="card">
                <div class="card-hdr"><i class="fas fa-users"></i><h2>All Users</h2><button class="btn-s btn-v" style="margin-left:auto" onclick="loadU()"><i class="fas fa-sync-alt"></i></button></div>
                <table id="uTbl"><thead><tr><th>User</th><th>Tag ID</th><th>Items</th><th>Actions</th></tr></thead><tbody id="uBody"></tbody></table>
                <div class="empty hidden" id="noU"><i class="fas fa-users"></i><p>No users</p></div>
            </div>
        </div>
        <div id="detailV" class="hidden">
            <button class="back" onclick="backList()"><i class="fas fa-arrow-left"></i>Back</button>
            <div class="card">
                <div class="u-hdr"><div class="av" id="dAv">U</div><div><h3 id="dName">User</h3><p id="dTag">Tag</p></div></div>
                <div class="sec-t"><i class="fas fa-bluetooth-b"></i><h4>BLE Accessories</h4></div>
                <table id="bleTbl"><thead><tr><th>Category</th><th>ID</th><th>Type</th></tr></thead><tbody id="bleBody"></tbody></table>
                <div class="empty hidden" id="noBle"><i class="fas fa-bluetooth-b"></i><p>No BLE items</p></div>
                <div class="sec-t"><i class="fas fa-broadcast-tower"></i><h4>UHF Accessories</h4></div>
                <table id="uhfTbl"><thead><tr><th>Category</th><th>ID</th></tr></thead><tbody id="uhfBody"></tbody></table>
                <div class="empty hidden" id="noUhf"><i class="fas fa-broadcast-tower"></i><p>No UHF items</p></div>
            </div>
        </div>
    </div>
</div>
<script>
let ws,reco;
function conn(){
    ws=new WebSocket('ws://'+location.hostname+':81/');
    ws.onopen=()=>{document.getElementById('ws').className='ws on';document.getElementById('wt').textContent='Live';if(reco){clearInterval(reco);reco=null}};
    ws.onclose=()=>{document.getElementById('ws').className='ws off';document.getElementById('wt').textContent='Offline';if(!reco)reco=setInterval(conn,3000)};
    ws.onerror=()=>ws.close();
    ws.onmessage=e=>{try{handleSt(JSON.parse(e.data))}catch(x){}};
}
function showP(n){['add','scan','view'].forEach(p=>{document.getElementById('p'+p.charAt(0).toUpperCase()+p.slice(1)).classList.remove('active');document.getElementById('t'+p.charAt(0).toUpperCase()+p.slice(1)).classList.remove('active')});document.getElementById('p'+n.charAt(0).toUpperCase()+n.slice(1)).classList.add('active');document.getElementById('t'+n.charAt(0).toUpperCase()+n.slice(1)).classList.add('active');if(n==='view')loadU()}
function ini(name,id){if(name)return name.split(' ').map(n=>n[0]).join('').toUpperCase().slice(0,2);return id?id.slice(0,2).toUpperCase():'?'}
function addUser(){if(!ws||ws.readyState!==1){alert('Not connected');return}ws.send(JSON.stringify({cmd:'addUser',userName:document.getElementById('addName').value.trim()}));document.getElementById('btnAdd').disabled=true}
function scanUser(){if(!ws||ws.readyState!==1){alert('Not connected');return}ws.send(JSON.stringify({cmd:'scanUser'}));document.getElementById('btnScan').disabled=true}
function handleSt(s){
    if(s.action===1){const b=document.getElementById('addSt'),m=document.getElementById('addMsg'),it=document.getElementById('addItems');b.classList.add('active');b.className='status active '+(s.state===3?(s.message.includes('success')?'ok':'err'):'wait');m.textContent=s.message;let h='';if(s.user_tag)h+='<div class="status-item"><i class="fas fa-user"></i> Tag: '+s.user_tag+'</div>';(s.accessories||[]).forEach(a=>h+='<div class="status-item"><i class="fas fa-microchip"></i> '+a.type+': '+(a.name||a.id)+'</div>');it.innerHTML=h;if(s.state===3){document.getElementById('btnAdd').disabled=false;setTimeout(()=>{b.classList.remove('active');document.getElementById('addName').value=''},2500)}}
    if(s.action===2){const b=document.getElementById('scanSt'),m=document.getElementById('scanMsg'),g=document.getElementById('cmpGrid'),it=document.getElementById('scanItems');b.classList.add('active');b.className='status active '+(s.state===3?(s.all_matched?'ok':'err'):'wait');m.textContent=s.message;if(s.state===3){g.classList.remove('hidden');document.getElementById('cM').textContent=s.matched_count;document.getElementById('cX').textContent=s.missing_count;document.getElementById('cE').textContent=s.extra_count;document.getElementById('btnScan').disabled=false}else{g.classList.add('hidden')}let h='';if(s.user_tag)h+='<div class="status-item"><i class="fas fa-user"></i> User: '+s.user_tag+'</div>';it.innerHTML=h}
    if(s.state===0){document.getElementById('addSt').classList.remove('active');document.getElementById('scanSt').classList.remove('active');document.getElementById('btnAdd').disabled=false;document.getElementById('btnScan').disabled=false}
}
async function loadU(){const bd=document.getElementById('uBody');bd.innerHTML='<tr><td colspan="4" style="text-align:center">Loading...</td></tr>';try{const r=await fetch('/api/users'),u=await r.json();bd.innerHTML='';if(!u.length){document.getElementById('uTbl').classList.add('hidden');document.getElementById('noU').classList.remove('hidden');return}document.getElementById('uTbl').classList.remove('hidden');document.getElementById('noU').classList.add('hidden');u.forEach(x=>{const tr=document.createElement('tr');tr.innerHTML='<td><div class="user-cell"><div class="av">'+ini(x.user_name,x.user_tag_id)+'</div><span class="un">'+(x.user_name||'Unnamed')+'</span></div></td><td><code style="background:#f5f5f5;padding:2px 5px;border-radius:3px;font-size:9px">'+x.user_tag_id+'</code></td><td>'+x.accessory_count+'</td><td class="ac"><button class="btn-s btn-v" onclick="viewU(\''+x.user_tag_id+'\',\''+(x.user_name||'')+'\')"><i class="fas fa-eye"></i></button><button class="btn-s btn-e" onclick="editN(this,\''+x.user_tag_id+'\')"><i class="fas fa-pen"></i></button><button class="btn-s btn-d" onclick="delU(\''+x.user_tag_id+'\')"><i class="fas fa-trash"></i></button></td>';bd.appendChild(tr)})}catch(e){console.error(e)}}
function editN(btn,id){const tr=btn.closest('tr'),sp=tr.querySelector('.un'),ac=tr.querySelector('.ac');sp.innerHTML='<input class="name-ed" value="'+(sp.textContent==='Unnamed'?'':sp.textContent)+'">';ac.innerHTML='<button class="btn-s btn-e" onclick="saveN(\''+id+'\',this)"><i class="fas fa-check"></i></button><button class="btn-s btn-d" onclick="loadU()"><i class="fas fa-times"></i></button>';tr.querySelector('.name-ed').focus()}
async function saveN(id,btn){const n=btn.closest('tr').querySelector('.name-ed').value.trim(),fd=new FormData();fd.append('user_id',id);fd.append('name',n);await fetch('/api/user/rename',{method:'POST',body:fd});loadU()}
async function delU(id){if(!confirm('Delete user?'))return;const fd=new FormData();fd.append('user_id',id);await fetch('/api/user/delete',{method:'POST',body:fd});loadU()}
async function viewU(id,name){document.getElementById('listV').classList.add('hidden');document.getElementById('detailV').classList.remove('hidden');document.getElementById('dAv').textContent=ini(name,id);document.getElementById('dName').textContent=name||'Unnamed';document.getElementById('dTag').textContent=id;try{const r=await fetch('/api/accessories?user_id='+encodeURIComponent(id)),a=await r.json(),ble=a.filter(x=>x.ble_type&&x.ble_type!=='-'),uhf=a.filter(x=>!x.ble_type||x.ble_type==='-');const bb=document.getElementById('bleBody');bb.innerHTML='';if(ble.length){document.getElementById('bleTbl').classList.remove('hidden');document.getElementById('noBle').classList.add('hidden');ble.forEach(x=>{const tr=document.createElement('tr');tr.innerHTML='<td>'+(x.category||'Unknown')+'</td><td><code>'+x.accessory_id+'</code></td><td>'+x.ble_type+'</td>';bb.appendChild(tr)})}else{document.getElementById('bleTbl').classList.add('hidden');document.getElementById('noBle').classList.remove('hidden')}const ub=document.getElementById('uhfBody');ub.innerHTML='';if(uhf.length){document.getElementById('uhfTbl').classList.remove('hidden');document.getElementById('noUhf').classList.add('hidden');uhf.forEach(x=>{const tr=document.createElement('tr');tr.innerHTML='<td>'+(x.category||'Unknown')+'</td><td><code>'+x.accessory_id+'</code></td>';ub.appendChild(tr)})}else{document.getElementById('uhfTbl').classList.add('hidden');document.getElementById('noUhf').classList.remove('hidden')}}catch(e){console.error(e)}}
function backList(){document.getElementById('detailV').classList.add('hidden');document.getElementById('listV').classList.remove('hidden')}
conn();loadU();
</script>
</body>
</html>
)rawliteral";
}
