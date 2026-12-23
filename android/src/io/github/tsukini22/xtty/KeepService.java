// The service in front while a computer is shown: Android leaves the process and its connection alive
package io.github.tsukini22.xtty;

import android.app.Notification;
import android.app.Service;
import android.content.Intent;
import android.content.pm.ServiceInfo;
import android.os.Build;
import android.os.IBinder;

public final class KeepService extends Service {
    private static final int ID = 1;

    @Override
    public int onStartCommand(Intent intent, int flags, int startId) {
        Notices.createChannels(this);

        Notification notification = Notices.build(this, Notices.KEEP, "xtty", "Connected");
        if (Build.VERSION.SDK_INT >= 34) this.startForeground(ID, notification, ServiceInfo.FOREGROUND_SERVICE_TYPE_SPECIAL_USE);
        else this.startForeground(ID, notification);
        return START_NOT_STICKY;
    }

    @Override
    public IBinder onBind(Intent intent) {return null;}

    // The application swiped away: nothing left to keep
    @Override
    public void onTaskRemoved(Intent rootIntent) {
        this.stopSelf();
    }
}
