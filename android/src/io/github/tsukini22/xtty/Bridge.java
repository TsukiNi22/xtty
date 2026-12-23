// window.xttyAndroid of the web client: a WebView has no Notification of its own
package io.github.tsukini22.xtty;

import android.app.NotificationManager;
import android.content.Context;
import android.webkit.JavascriptInterface;

final class Bridge {
    private static final int LIMIT = 256; // characters of a title or a body

    private final Context _context;
    private int _next = 2; // 1 = the one of the service

    Bridge(Context context) {this._context = context;}

    private static String cut(String text) {
        if (text == null) return "";
        return text.length() > LIMIT ? text.substring(0, LIMIT) : text;
    }

    @JavascriptInterface
    public synchronized void post(String title, String body) {
        NotificationManager manager = (NotificationManager) this._context.getSystemService(Context.NOTIFICATION_SERVICE);

        // Refused by the user: the system drops it
        manager.notify(this._next, Notices.build(this._context, Notices.COMMANDS, cut(title), cut(body)));
        this._next = this._next >= 32 ? 2 : this._next + 1;
    }
}
