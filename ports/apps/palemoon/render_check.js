// Rendering check of the platform build, for xpcshell.exe: a page is laid
// out and drawn without a window, and the result is written as a PNG file.
//   xpcshell.exe render_check.js [URL] [output file, default shot.png]
// The default page has text in two families with bold, italic and
// underline, a gradient and a rounded border. The last line of the output
// is "shot done".
var Cc = Components.classes, Ci = Components.interfaces, Cu = Components.utils;
Cu.import("resource://gre/modules/Services.jsm");
var page = arguments[0] || "data:text/html,<body style='background:%23ffe;font:20px Arial'><h1 style='color:%23036'>Windows NT 3.51</h1><p>Rendered by <b>UXP</b> without a window.</p><div style='width:200px;height:60px;background:linear-gradient(to right,red,blue);border:4px solid green;border-radius:12px'></div><p style='font-family:Times New Roman'>Times, <i>italic</i>, <u>underline</u> &mdash; &euro; &auml;&ouml;&uuml;</p></body>";
var out = arguments[1] || "shot.png";
var width = 640, height = 400;
function spin(cond, limit) {
  var th = Services.tm.currentThread, n = 0;
  while (!cond() && n++ < limit) th.processNextEvent(true);
  return cond();
}
try {
  var browser = Services.appShell.createWindowlessBrowser(true);
  var nav = browser.QueryInterface(Ci.nsIWebNavigation);
  var docShell = browser.QueryInterface(Ci.nsIInterfaceRequestor).getInterface(Ci.nsIDocShell);
  docShell.QueryInterface(Ci.nsIBaseWindow).setPositionAndSize(0, 0, width, height, false);
  var loaded = false;
  var listener = {
    QueryInterface: function (iid) {
      if (iid.equals(Ci.nsIWebProgressListener) || iid.equals(Ci.nsISupportsWeakReference) || iid.equals(Ci.nsISupports)) return this;
      throw Components.results.NS_ERROR_NO_INTERFACE;
    },
    onStateChange: function (wp, req, flags, status) {
      if ((flags & Ci.nsIWebProgressListener.STATE_STOP) && (flags & Ci.nsIWebProgressListener.STATE_IS_WINDOW)) loaded = true;
    },
    onProgressChange: function () {}, onLocationChange: function () {}, onStatusChange: function () {}, onSecurityChange: function () {}
  };
  var progress = docShell.QueryInterface(Ci.nsIInterfaceRequestor).getInterface(Ci.nsIWebProgress);
  progress.addProgressListener(listener, Ci.nsIWebProgress.NOTIFY_STATE_WINDOW);
  nav.loadURI(page, 0, null, null, null);
  print("loaded: " + spin(() => loaded, 100000));
  var win = docShell.QueryInterface(Ci.nsIInterfaceRequestor).getInterface(Ci.nsIDOMWindow);
  var doc = win.document;
  print("title/body: " + doc.documentElement.nodeName + " " + doc.body.textContent.substring(0, 30));
  var canvas = doc.createElementNS("http://www.w3.org/1999/xhtml", "canvas");
  canvas.width = width; canvas.height = height;
  var ctx = canvas.getContext("2d");
  ctx.drawWindow(win, 0, 0, width, height, "rgb(255,255,255)");
  var url = canvas.toDataURL("image/png");
  print("data url length: " + url.length);
  var bytes = atob(url.substring(url.indexOf(",") + 1));
  var file = Services.dirsvc.get("CurWorkD", Ci.nsIFile); file.append(out);
  var stream = Cc["@mozilla.org/network/file-output-stream;1"].createInstance(Ci.nsIFileOutputStream);
  stream.init(file, 0x02 | 0x08 | 0x20, 0o644, 0);
  var bin = Cc["@mozilla.org/binaryoutputstream;1"].createInstance(Ci.nsIBinaryOutputStream);
  bin.setOutputStream(stream); bin.writeBytes(bytes, bytes.length); bin.close();
  print("written: " + file.path + " " + bytes.length);
  browser.close();
} catch (e) { print("EXCEPTION: " + e + "\n" + (e.stack || "")); }
print("shot done");
