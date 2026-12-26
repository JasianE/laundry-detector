# Source file layout

For `firmware/stm32f446re`:

- **`main.c` is only the application:** setup and the main loop. A helper moves to its
  own file when it has its own job (such as the LED), when another file needs it, or
  when it hides what `main` is doing.
- **Headers sit beside their `.c` file in `src`,** because the two change together.
  `Core/Inc` is only for the chip's register headers, so `startup.c` is in `src`.
- **Functions are `static` unless another file calls them.** The header then lists
  everything a module offers.
