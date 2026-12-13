# Pod pinout (ESP32-S3R8)

Pins set in the board overlay are marked **set**. Pins marked *proposed* are
the EVT layout, picked to stay clear of the octal-PSRAM pins (GPIO 33 to 37) and the
strapping pins.

| Function | GPIO | Notes |
|---|---|---|
| Push-to-talk (floating cap tact switch) | 0 | **set** `CONFIG_HOMEHUB_BUTTON_GPIO`. Also BOOT. |
| Hall switch (DRV5032FA, open drain) | 4 | **set** `CONFIG_CLIPPY_HALL_GPIO`. Internal pull-up; low = locked onto a back plate. On the PCB underside, on axis. |
| Touch ring under the cap rim | 5 (TOUCH5) | **set**. Copper ring r 14.6 to 16.0 mm on the PCB top. |
| Haptic coin motor | 7 | **set**. Drives an AO3400 low-side FET with a 1N4148 flyback diode. |
| Status LED ring (12× SK6805-EC15) | 38 | **set**. LITE only. FACE uses the display ring instead. |
| USB D− / D+ | 19 / 20 | Native USB Serial/JTAG over USB-C. |
| I2S MCLK / BCLK / WS / DOUT / DIN | 14 / 15 / 16 / 17 / 18 | *proposed*. ES8311 codec. |
| I2C SDA / SCL (ES8311 control) | 8 / 9 | *proposed* |
| Amp enable (NS4150B) | 41 | *proposed* |
| AMOLED QSPI CS / CLK / D0 to D3 | 12 / 11 / 1, 2, 3, 6 | *proposed*. FACE only. CO5300. |
| AMOLED RST / TE | 13 / 21 | *proposed* |
| Charger status (TP4054 CHRG) | 39 | *proposed* |
| Battery sense (100k/100k divider) | 10 (ADC1_CH9) | *proposed*. ADC1 works while the radio is on; ADC2 doesn't. |

## The garment side

Nothing. The back plate is passive: a glass-filled nylon disc with three lugs,
a TPU overmould and one Ø6 × 1.5 mm N52 magnet. No contacts, no chip.

All mechanical numbers live in [`dims.json`](dims.json).
`tools/check_dims.py` checks the twist-lock for every fabric from silk to fleece,
and the Hall field at the sensor.
