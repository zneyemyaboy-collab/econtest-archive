# VSCode build and flash

This project keeps the original Keil project and adds a parallel VSCode workflow
based on CMake, ARM GNU Toolchain, Ninja, and STM32CubeProgrammer.

## Required tools

Install these tools and make sure their command line programs are in `PATH`:

- ARM GNU Toolchain: `arm-none-eabi-gcc`, `arm-none-eabi-objcopy`, `arm-none-eabi-size`
- CMake: `cmake`
- Ninja: `ninja`
- STM32CubeProgrammer: `STM32_Programmer_CLI`

Recommended VSCode extensions:

- CMake Tools
- C/C++
- Cortex-Debug

## VSCode tasks

Open this folder in VSCode, then run tasks with `Terminal > Run Task...`.

- `Configure`: configure `build/gcc-debug`
- `Build`: build `G474.elf`, `G474.hex`, and `G474.bin`
- `Flash`: build and flash `build/gcc-debug/G474.hex` through ST-LINK/SWD
- `Erase`: erase the target flash through ST-LINK/SWD
- `Clean`: clean the CMake build output

The default flash command is:

```powershell
STM32_Programmer_CLI -c port=SWD mode=UR reset=HWrst -w build/gcc-debug/G474.hex -v -rst
```

## Notes

- Source files are listed explicitly in `CMakeLists.txt` to match the current
  Keil project and avoid compiling old alternate files with duplicate symbols.
- The Keil-only CMSIS-DSP library `arm_cortexM4lf_math.lib` is not linked by
  this GCC build. The project keeps `arm_math.h` includes and the
  `ARM_MATH_CM4` / `ARM_MATH_DSP` definitions.
- The linker enables `_printf_float` because the LCD code formats floating
  point values with `%.3f`.
