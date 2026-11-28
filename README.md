# Settings

The System Settings application for Cutefish Desktop (With custom accent colors slider, matugen and tint)

<img width="862" height="741" alt="image" src="https://github.com/user-attachments/assets/f28c2ebb-204f-4390-86e3-697c3bd7270c" />




## Dependencies

Settings is built on [cutefish-toolkit](https://github.com/someone-idont-know/cutefish-toolkit.git)
and the clients of [cutefish-framework](https://github.com/someone-idont-know/cutefish-framework.git);
install those first.

Arch/Manjaro Dependencies:
```shell
sudo pacman -S cmake pkgconf icu libxcrypt fontconfig libxcursor libxkbcommon expat systemd-libs
```

Debian/Ubuntu Dependencies:
```shell
sudo apt install cmake pkg-config libicu-dev libcrypt-dev libfontconfig-dev libxcursor-dev libxkbcommon-dev libexpat1-dev libsystemd-dev
```

## Build

```shell
mkdir build
cd build
cmake -DCMAKE_INSTALL_PREFIX:PATH=/usr ..
make
sudo make install
```

## License

BSD-3-Clause; see [LICENSE](LICENSE).
