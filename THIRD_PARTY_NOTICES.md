# Third-party notices

xtty is under the [MIT license](LICENSE). It uses:

| Project | Used for | License | How |
| ------- | -------- | ------- | --- |
| [libutils](https://github.com/TsukiNi22/libutils) | arguments, errors | MIT | static link |
| [libx](https://github.com/TsukiNi22/libx) | shared parts of the x applications | MIT | static link |
| [Qt 6](https://www.qt.io) | graphical interface | LGPL-3.0 | dynamic link |
| [OpenSSL](https://openssl.org) | cryptography | Apache-2.0 | dynamic link |
| [JSON for Modern C++](https://github.com/nlohmann/json) | settings and data | MIT | headers |
| [OpenSSH](https://www.openssh.com) | SSH connections | BSD | separate program |
| [xterm.js](https://xtermjs.org) 5 and its fit addon | terminal of the web client | MIT | copied in `web/vendor` |

The license texts of the copied files are next to them (`web/vendor/LICENSE-*.txt`).
