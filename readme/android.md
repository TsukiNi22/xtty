# Android application and direct mode

The application shows the web client of a computer running `xtty`, without SSH on the phone.

## On the computer
```bash
xtty direct on     # listen with TLS for paired devices, port 47920
xtty pair          # code and QR of a new device, then approve it
xtty devices       # trust, ban or remove them
```

## On the phone
Scan the code of `xtty pair`, or type the address of the computer.

## Build the application
Android SDK, Java 17 and the [Android shell](https://github.com/TsukiNi22/libx/tree/main/android/shell) of libx.

```bash
bash ../libx/android/shell/build_apk.sh android/app.conf
```

The signing key `android/release.jks` is created on the first build and never committed.

## Signing in CI
| Secret | Content |
| ------ | ------- |
| `XTTY_ANDROID_KEYSTORE` | `release.jks` in base64 |
| `XTTY_ANDROID_KEYSTORE_PASS` | its password |

Without them the workflow builds no APK.
