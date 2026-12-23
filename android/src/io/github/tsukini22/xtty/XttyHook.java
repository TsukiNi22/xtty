// The native side of the web client: its notifications, the service that keeps it connected
package io.github.tsukini22.xtty;

import android.Manifest;
import android.app.Activity;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.os.Build;
import android.webkit.WebView;
import io.github.tsukini22.x.shell.Hook;

public final class XttyHook implements Hook {
    private static final String NAME = "xttyAndroid";
    private static final int REQUEST = 40; // the shell has its own codes

    private Activity _activity;
    private WebView _web;

    // The shell only loads pages of the pinned host in this view: nothing else reaches the interface
    @Override
    public void opening(Activity activity, WebView web, String origin) {
        this.closed();
        this._activity = activity;
        this._web = web;
        Notices.createChannels(activity);
        web.addJavascriptInterface(new Bridge(activity.getApplicationContext()), NAME);
        if (Build.VERSION.SDK_INT >= 33
            && activity.checkSelfPermission(Manifest.permission.POST_NOTIFICATIONS) != PackageManager.PERMISSION_GRANTED)
            activity.requestPermissions(new String[]{Manifest.permission.POST_NOTIFICATIONS}, REQUEST);

        Intent keep = new Intent(activity, KeepService.class);
        try {
            if (Build.VERSION.SDK_INT >= 26) activity.startForegroundService(keep);
            else activity.startService(keep);
        } catch (RuntimeException e) { /* refused in the background: the terminal works without it */ }
    }

    @Override
    public void closed() {
        if (this._web != null) this._web.removeJavascriptInterface(NAME);
        if (this._activity != null) this._activity.stopService(new Intent(this._activity, KeepService.class));
        this._web = null;
        this._activity = null;
    }
}
