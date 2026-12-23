// The notifications of the application: their channels and how they are built
package io.github.tsukini22.xtty;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.content.Context;
import android.content.Intent;
import android.os.Build;

final class Notices {
    static final String KEEP = "keep"; // the silent one of the connection
    static final String COMMANDS = "commands"; // end of a command, message of a program

    private Notices() {}

    static void createChannels(Context context) {
        if (Build.VERSION.SDK_INT < 26) return;

        NotificationManager manager = context.getSystemService(NotificationManager.class);
        manager.createNotificationChannel(new NotificationChannel(KEEP, "Connection", NotificationManager.IMPORTANCE_MIN));
        manager.createNotificationChannel(new NotificationChannel(COMMANDS, "Commands", NotificationManager.IMPORTANCE_DEFAULT));
    }

    // A touch brings the application back
    static Notification build(Context context, String channel, String title, String body) {
        Notification.Builder builder = Build.VERSION.SDK_INT < 26 ? new Notification.Builder(context) : new Notification.Builder(context, channel);
        Intent launch = context.getPackageManager().getLaunchIntentForPackage(context.getPackageName());
        int flags = PendingIntent.FLAG_UPDATE_CURRENT | (Build.VERSION.SDK_INT < 23 ? 0 : PendingIntent.FLAG_IMMUTABLE);

        builder.setSmallIcon(R.drawable.ic_notify).setContentTitle(title).setContentText(body).setAutoCancel(true);
        if (launch != null) builder.setContentIntent(PendingIntent.getActivity(context, 0, launch, flags));
        return builder.build();
    }
}
