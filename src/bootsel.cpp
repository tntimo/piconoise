#include "bootsel.h"
#include "pico/stdlib.h"
#include "hardware/sync.h"
#include "hardware/structs/ioqspi.h"
#include "hardware/structs/sio.h"

// Reads the BOOTSEL button (flash chip select pin), from raspberrypi/pico-examples
// picoboard/button. Runs from RAM with interrupts off, for an estimated 20-40 us
// (unmeasured), well under the queued audio (QUEUE_FRAMES in piconoise.cpp).
bool __no_inline_not_in_flash_func(bootsel_pressed)() {
    uint32_t flags = save_and_disable_interrupts();
    hw_write_masked(
        &ioqspi_hw->io[1].ctrl,
        GPIO_OVERRIDE_LOW << IO_QSPI_GPIO_QSPI_SS_CTRL_OEOVER_LSB,
        IO_QSPI_GPIO_QSPI_SS_CTRL_OEOVER_BITS
    );
    // Lets the floated CS pin settle before reading it. The count is the
    // example's, not measured. No sleep call: sleep functions live in flash,
    // which is unavailable here.
    for (volatile int i = 0; i < 1000; ++i);
    bool pressed = !(sio_hw->gpio_hi_in & SIO_GPIO_HI_IN_QSPI_CSN_BITS);
    hw_write_masked(
        &ioqspi_hw->io[1].ctrl,
        GPIO_OVERRIDE_NORMAL << IO_QSPI_GPIO_QSPI_SS_CTRL_OEOVER_LSB,
        IO_QSPI_GPIO_QSPI_SS_CTRL_OEOVER_BITS
    );
    restore_interrupts(flags);
    return pressed;
}
