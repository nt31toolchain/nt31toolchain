// Checks of the XPCOM services of the platform build, for xpcshell.exe:
//   xpcshell.exe xpcshell_check.js
// Each line of the output starts with "ok" or "FAIL"; the last line is
// "done2".
var Cc = Components.classes, Ci = Components.interfaces, Cu = Components.utils;
function check(name, f) {
  try { var r = f(); print((r === false ? "FAIL " : "ok   ") + name + (r !== true && r !== false ? ": " + r : "")); }
  catch (e) { print("FAIL " + name + ": " + e); }
}
check("xulappinfo", () => { var i = Cc["@mozilla.org/xre/app-info;1"].getService(Ci.nsIXULRuntime); return i.OS + " " + i.XPCOMABI; });
check("sysinfo", () => { var s = Cc["@mozilla.org/system-info;1"].getService(Ci.nsIPropertyBag2); return s.getProperty("name") + " " + s.getProperty("version"); });
check("directory service", () => Cc["@mozilla.org/file/directory_service;1"].getService(Ci.nsIProperties).get("CurWorkD", Ci.nsIFile).path.length > 0);
check("file write/read", () => {
  var f = Cc["@mozilla.org/file/directory_service;1"].getService(Ci.nsIProperties).get("TmpD", Ci.nsIFile);
  f.append("nt31-xpc-test.txt");
  var o = Cc["@mozilla.org/network/file-output-stream;1"].createInstance(Ci.nsIFileOutputStream);
  o.init(f, 0x02 | 0x08 | 0x20, 0o644, 0); o.write("hello nt3\n", 10); o.close();
  var i = Cc["@mozilla.org/network/file-input-stream;1"].createInstance(Ci.nsIFileInputStream);
  i.init(f, 0x01, 0, 0);
  var s = Cc["@mozilla.org/scriptableinputstream;1"].createInstance(Ci.nsIScriptableInputStream);
  s.init(i); var t = s.read(100); s.close(); var size = f.fileSize; f.remove(false);
  return t == "hello nt3\n" && size == 10 && !f.exists();
});
check("sha256 (NSS)", () => {
  var h = Cc["@mozilla.org/security/hash;1"].createInstance(Ci.nsICryptoHash);
  h.init(h.SHA256); var d = [97, 98, 99]; h.update(d, 3);
  return h.finish(true) == "ungWv48Bz+pBQUDeXa4iI7ADYaOWF3qctBD/YfIAFa0=";
});
check("random (NSS)", () => { var r = Cc["@mozilla.org/security/random-generator;1"].createInstance(Ci.nsIRandomGenerator); var b = r.generateRandomBytes(16); return b.length == 16; });
check("unicode converter", () => { var c = Cc["@mozilla.org/intl/scriptableunicodeconverter"].createInstance(Ci.nsIScriptableUnicodeConverter); c.charset = "windows-1252"; return c.ConvertToUnicode("\xE4\xF6\xFC") == "äöü"; });
check("io service / URI", () => { var io = Cc["@mozilla.org/network/io-service;1"].getService(Ci.nsIIOService); var u = io.newURI("http://user@example.org:8080/a/b?c#d", null, null); return u.host == "example.org" && u.port == 8080 && u.path == "/a/b?c#d"; });
check("IDN", () => Cc["@mozilla.org/network/idn-service;1"].getService(Ci.nsIIDNService).convertUTF8toACE("bücher.de") == "xn--bcher-kva.de");
check("storage (sqlite)", () => {
  var st = Cc["@mozilla.org/storage/service;1"].getService(Ci.mozIStorageService);
  var db = st.openSpecialDatabase("memory");
  db.executeSimpleSQL("CREATE TABLE t (a INTEGER, b TEXT)");
  db.executeSimpleSQL("INSERT INTO t VALUES (7, 'seven'), (35, 'thirty-five')");
  var q = db.createStatement("SELECT sum(a), group_concat(b) FROM t"); q.executeStep();
  var r = q.getInt32(0) + " " + q.getString(1); q.finalize(); db.close(); return r == "42 seven,thirty-five";
});
check("prefs", () => { var p = Cc["@mozilla.org/preferences-service;1"].getService(Ci.nsIPrefBranch); p.setIntPref("nt3.test", 42); return p.getIntPref("nt3.test") == 42; });
check("timer + event loop", () => {
  var done = false; var t = Cc["@mozilla.org/timer;1"].createInstance(Ci.nsITimer);
  t.initWithCallback({ notify: function () { done = true; } }, 50, Ci.nsITimer.TYPE_ONE_SHOT);
  var th = Cc["@mozilla.org/thread-manager;1"].getService().currentThread; var n = 0;
  while (!done && n++ < 100000) th.processNextEvent(true);
  return done;
});
check("jsm import (Services)", () => { Cu.import("resource://gre/modules/Services.jsm"); return Services.appinfo !== undefined && Services.io !== undefined; });
check("zip reader class", () => Cc["@mozilla.org/libjar/zip-reader;1"].createInstance(Ci.nsIZipReader) != null);
check("xml parse (DOMParser)", () => { var p = Cc["@mozilla.org/xmlextras/domparser;1"].createInstance(Ci.nsIDOMParser); var d = p.parseFromString("<a><b x='1'>t</b></a>", "text/xml"); return d.documentElement.firstChild.getAttribute("x") == "1"; });
check("Intl (ICU)", () => new Intl.NumberFormat("de-DE").format(1234567.5) == "1.234.567,5");

check("http over loopback", () => {
  Cu.import("resource://gre/modules/NetUtil.jsm");
  var server = Cc["@mozilla.org/network/server-socket;1"].createInstance(Ci.nsIServerSocket);
  server.init(-1, true, -1);
  var body = "hello from nt3 server";
  server.asyncListen({
    onSocketAccepted: function (s, transport) {
      var input = transport.openInputStream(0, 0, 0).QueryInterface(Ci.nsIAsyncInputStream);
      var out = transport.openOutputStream(0, 0, 0);
      input.asyncWait({
        onInputStreamReady: function (stream) {
          try { stream.available(); } catch (e) {}
          var resp = "HTTP/1.0 200 OK\r\nContent-Type: text/plain\r\nContent-Length: " + body.length + "\r\nConnection: close\r\n\r\n" + body;
          out.write(resp, resp.length); out.close(); stream.close();
        }
      }, 0, 0, Cc["@mozilla.org/thread-manager;1"].getService().currentThread);
    },
    onStopListening: function () {}
  });
  var result = null, done = false;
  var channel = NetUtil.newChannel({ uri: "http://127.0.0.1:" + server.port + "/x", loadUsingSystemPrincipal: true });
  NetUtil.asyncFetch(channel, function (stream, status) {
    try { result = NetUtil.readInputStreamToString(stream, stream.available()); } catch (e) { result = "error " + status; }
    done = true;
  });
  var th = Cc["@mozilla.org/thread-manager;1"].getService().currentThread; var n = 0;
  while (!done && n++ < 200000) th.processNextEvent(true);
  server.close();
  if (result != body) { print("     got: " + result); return false; }
  return true;
});
check("ctypes: calls and callback (libffi)", () => {
  Cu.import("resource://gre/modules/ctypes.jsm");
  var kernel = ctypes.open("kernel32.dll"), crt = ctypes.open("crtdll.dll");
  var mulDiv = kernel.declare("MulDiv", ctypes.winapi_abi, ctypes.int32_t, ctypes.int32_t, ctypes.int32_t, ctypes.int32_t);
  var pow = crt.declare("pow", ctypes.default_abi, ctypes.double, ctypes.double, ctypes.double);
  var ldexp = crt.declare("ldexp", ctypes.default_abi, ctypes.double, ctypes.double, ctypes.int);
  var strlen = crt.declare("strlen", ctypes.default_abi, ctypes.size_t, ctypes.char.ptr);
  var compareType = ctypes.FunctionType(ctypes.default_abi, ctypes.int, [ctypes.voidptr_t, ctypes.voidptr_t]);
  var qsort = crt.declare("qsort", ctypes.default_abi, ctypes.void_t, ctypes.voidptr_t, ctypes.size_t, ctypes.size_t, compareType.ptr);
  var values = ctypes.int32_t.array()([5, 3, 9, 1, 7]);
  var calls = 0;
  var compare = compareType.ptr(function (a, b) {
    calls++;
    return ctypes.cast(a, ctypes.int32_t.ptr).contents - ctypes.cast(b, ctypes.int32_t.ptr).contents;
  });
  qsort(values, 5, 4, compare);
  var sorted = [values[0], values[1], values[2], values[3], values[4]].join(",");
  var ok = mulDiv(6, 70, 10) == 42 && pow(2, 10) == 1024 && ldexp(1.5, 4) == 24 &&
           strlen("twelve chars") == 12 && sorted == "1,3,5,7,9" && calls > 0;
  kernel.close(); crt.close();
  if (!ok) print("     got: " + [mulDiv(6, 70, 10), pow(2, 10), ldexp(1.5, 4), sorted, calls].join(" | "));
  return ok;
});
check("ctypes: error code of the system after a call", () => {
  var kernel = ctypes.open("kernel32.dll");
  var deleteFile = kernel.declare("DeleteFileW", ctypes.winapi_abi, ctypes.bool, ctypes.char16_t.ptr);
  var result = deleteFile("\\no such directory\\no such file");
  var error = ctypes.winLastError;
  kernel.close();
  if (result || (error != 2 && error != 3)) print("     got: " + result + " | " + error);
  return !result && (error == 2 || error == 3);
});
check("json + typed arrays + regexp", () => JSON.stringify({a: [1, 2, new Uint8Array([3])[0]]}) == '{"a":[1,2,3]}' && /(\d+)-\1/.test("12-12"));
print("done2");
