# `mpu6050` driver for `stm32`

## description

platform-agnostic c++ driver for the `mpu6050` 6-DoF accelerometer and gyroscope

### note on c++ code and compatibility with compilers on github CI runners
it seems the ubuntu-latest runner only has gcc13, so we cant use some of the latest c++23 features, which is a bummer. a solution would be to configure the CI run environment to install the latest gcc before building. for now, i will refrain from using c++ features that cant compile with gcc13

## NEW cmake presets

build and run tests on the host:
```bash
$ cmake --workflow apple-clang-debug
```

cross-compile the library using the `stm32f3` toolchain
```bash
$ cmake --workflow stm32f3-debug
```

### cmake notes

- use `cmake --build <build-dir> -LAH` to list all the available `option()` settings. use `-LH` to omit `option()` settings marked as 'advanced'
- [this](https://discourse.cmake.org/t/looking-for-general-advice-on-using-toolchain-files/4596) is a forum post asking exactly the questions i have about cmake toolchain files. BUT IT REMAINS UNANSWERED !!!!

- TODO: summarize and document all the cmake build/configure options available, eg `"PROJECT_ENABLE_WARNINGS_AS_ERRORS": true` in the preset file

## notes for compiling and uploading the example code to the device

the `cmake` build configuration uses presets, so examine the `CMakePresets.json` file for details, or use `cmake --list-presets`. usually, the `debug` preset is used for development, as shown in the example invocations below.

### instructions

from the desired example directory:

1. generate the build system with `cmake` from the root directory of this project. then, invoke the build system to compile the project. in this example, we use the `debug` preset
```bash
$ cmake --preset debug
$ cmake --build --preset debug
```

2. there are two options:
    1. the nucleo board offers a 'convenient' way to flash the device; simply connect the device to a host pc, and it should appear as a removable drive. then 'drag and drop' the binary file to the drive. sources online say the board should copy the binary file to the flash. so, simply copy the `build/src/main_app.bin` file to the removeable drive (probably called something like `NODE_XXXXX` in the file system).

    2. instead of 'drag and drop', use the custom cmake target i made for this purpose. note the destination volume name is hardcoded in the cmake file, so change it if necessary
    ```bash
    $ cmake --build --preset debug --target flash
    ```

## dependencies

- ARM cross-compiler toolchain
    - to use any of the build scripts in this project, the cross compiler toolchain should be available on the `PATH`, eg `arm-none-eabi-gcc` (etc.) should be available.
- STM32CubeF3 [add a github link here]
- OpenOCD [only for debugging purposes]

## links

- [](https://www.sparkfun.com/accel-gyro-guide)
- [](https://invensense.tdk.com/wp-content/uploads/2015/02/MPU-6000-Register-Map1.pdf)
- [](https://invensense.tdk.com/wp-content/uploads/2015/02/MPU-6000-Datasheet1.pdf)
- [](https://learn.adafruit.com/mpu6050-6-dof-accelerometer-and-gyro/downloads)
- [](https://www.electronotics.com/static/datasheets/gy-521_mpu-6050_3-axis_gyroscope_and_acceleration_sensor_en_3.pdf)
- [](https://mjwhite8119.github.io/Robots/mpu6050)

- [cmake example project with cross-platform/mcu focus](https://github.com/Thurnheer/match3_embedded)

## debug/notes

- problem: the hal i2c functions return i2c error code `AF`, which i think means there was no ack from the intended i2c device.
    - solution: ensure the i2c address is properly formatted for the hal i2c interface. for example, the datasheet of the mpu6050 says its base i2c address is `0x68`. to specify this address in hal i2c functions, you must first left shift this address by `1`, ie use `0xD0` as the base address. remember this device address corresponds to the `AD0` pin being tied low, and might be different for other `AD0` configurations.
