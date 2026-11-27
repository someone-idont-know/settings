# Settings

The System Settings application for Cutefish Desktop (With custom accent colors slider, matugen and tint)

<img width="1121" height="765" alt="image" src="https://github.com/user-attachments/assets/9629cec6-772d-4c0e-b384-a771d4535026" />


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
