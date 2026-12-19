set -eu
mkdir -p build
for mode in RX_ONLY SLIPSTREAM_ALLOW_ACTIVE; do
 clang -D$mode -DSTM32G431xx -DGIT_REMOTE='"github.com/normaldotcom/canable2-fw.git"' -DGIT_VERSION='"test"' -IDrivers/CMSIS/Include -IDrivers/CMSIS/Device/ST/STM32G4xx/Include -IDrivers/STM32G4xx_HAL_Driver/Inc -Iinc -IMiddlewares/ST/STM32_USB_Device_Library/Core/Inc -IMiddlewares/ST/STM32_USB_Device_Library/Class/CDC/Inc -Wno-pointer-to-int-cast -Wno-int-to-pointer-cast -Wno-cpp -O2 -Wl,-dead_strip tests/mode.c -o build/$mode
 build/$mode
 echo "$mode passed"
done
