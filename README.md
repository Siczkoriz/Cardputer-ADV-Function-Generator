Cardputer ADV Function Generator

A compact and portable function generator for the M5Stack Cardputer ADV, using only the device's built-in hardware and its 3.5 mm audio output.

The main goal of this project is to transform the Cardputer ADV into a small signal generator without requiring an external DAC, amplifier, PCB, or additional electronic modules.

Features
Frequency range from 10 Hz to 20 kHz
Direct frequency input using the Cardputer keyboard
Sine wave
Square wave
Triangle wave
White noise
Pink noise
Digital amplitude adjustment
Experimental digital offset adjustment
Output ON/OFF control
Waveform preview on the built-in display
Pink waveform visualization
Flicker-free graphical interface using M5Canvas
Uses the built-in 3.5 mm audio output
No external hardware required
Hardware Required
M5Stack Cardputer ADV
USB-C cable for programming
3.5 mm audio cable

Optional equipment for testing:

Oscilloscope
True RMS multimeter
3.5 mm to BNC cable
3.5 mm to alligator clip cable
Signal Path

The signal is generated digitally by the ESP32-S3 and sent through the Cardputer ADV internal audio system.

Keyboard
↓
User Interface
↓
Waveform Generator
↓
Amplitude Control
↓
Digital Audio
↓
Internal Audio Codec
↓
3.5 mm Audio Output

Because the project uses the built-in audio output, voltage amplitude and DC offset are not intended to provide laboratory-grade accuracy.

Supported Waveforms
Sine Wave

Standard sinusoidal waveform.

Useful for:

Frequency response tests
Audio amplifier testing
Filter testing
Oscilloscope testing
General electronics experiments
Square Wave

Digital-style square waveform.

At higher frequencies, the waveform may become rounded because of the limited bandwidth of the internal audio system.

Triangle Wave

Linear rising and falling waveform.

Useful for:

Amplifier testing
Filter experiments
Educational demonstrations
General signal testing
White Noise

Pseudo-random broadband noise.

Useful for:

Audio testing
Filter analysis
Speaker experiments
Frequency response experiments
Pink Noise

Filtered noise with reduced energy as frequency increases.

Useful mainly for:

Audio system testing
Speaker testing
Acoustic experiments
Frequency response analysis
Frequency Range

Minimum: 10 Hz
Maximum: 20,000 Hz

Frequency can be entered directly using the Cardputer keyboard.

Examples:

10 Hz
100 Hz
440 Hz
1,000 Hz
2,500 Hz
10,000 Hz
20,000 Hz

Keyboard Controls
Key	Function
1	Sine wave
2	Square wave
3	Triangle wave
4	White noise
5	Pink noise
W	Select next waveform
F	Edit frequency
A	Edit amplitude
O	Edit digital offset
SPACE	Output ON / OFF
ENTER	Confirm value
BACKSPACE	Delete last character
ESC	Cancel editing
Display

The upper section of the Cardputer display shows a graphical representation of the selected waveform.

The waveform is displayed in pink.

The graphical waveform is only a visual preview. It does not represent a real oscilloscope measurement of the physical output.

The lower section of the display shows information such as:

Selected waveform
Frequency
Amplitude
Offset
Output status
Flicker-Free Interface

The graphical interface uses M5Canvas instead of continuously clearing and redrawing the physical LCD.

This significantly reduces visible display flickering.

The display is updated mainly when a parameter changes.

Static waveforms such as:

Sine
Square
Triangle

remain stable on the display.

White noise and pink noise can be periodically refreshed to provide a dynamic visual representation.

Digital Amplitude Control

Amplitude is controlled digitally before audio samples are sent to the internal codec.

Typical settings include:

10%
20%
50%
75%
100%

The real output voltage depends on several factors:

Audio codec characteristics
Internal headphone output stage
Connected load
Frequency
Digital volume setting

A future version may include software calibration based on oscilloscope measurements.

Digital Offset

The firmware includes an experimental digital offset adjustment.

However, the Cardputer ADV audio output is designed primarily for AC audio signals.

Because of this, a true DC offset is not guaranteed.

For example:

Offset +20%
Offset 0%
Offset -20%

can mathematically modify the generated waveform, but the internal audio hardware may reduce or block the DC component.

The offset function should therefore currently be considered experimental.

Arduino IDE Requirements

Recommended environment:

Arduino IDE 2.x
M5Stack board package
M5Cardputer library
M5Unified
M5GFX

Select the appropriate M5Stack Cardputer board before compiling and uploading the firmware.

Installation
Download or clone this repository.
Open the .ino file in Arduino IDE.
Connect the Cardputer ADV using USB-C.
Select the appropriate M5Stack board.
Select the correct COM port.
Compile the project.
Upload the firmware to the Cardputer ADV.
Connect a 3.5 mm cable to the audio output.
Test the signal using an oscilloscope or other suitable equipment.
Bootloader Mode

If the Cardputer ADV is not detected by the computer:

Turn the device off.
Hold the G0 button.
Connect the USB-C cable.
Release the button.
Select the new serial port in Arduino IDE.
Upload the firmware again.
Current Version

v1.03

Main features of this version:

Sine wave generation
Square wave generation
Triangle wave generation
White noise generation
Pink noise generation
Frequency input from keyboard
Digital amplitude adjustment
Experimental offset adjustment
Waveform preview
Pink waveform visualization
Flicker reduction using graphical buffers
Cardputer ADV keyboard compatibility improvements
Backspace support
ESC support
Output ON/OFF control
Known Limitations

This project intentionally uses no external signal-generation hardware.

Because of this:

Output amplitude is not precision calibrated
Maximum voltage depends on the internal audio circuit
True DC offset is not guaranteed
Square waves lose high-frequency harmonics
Triangle waves may become less accurate near the upper frequency limit
High-frequency signals are limited by the audio sample rate and output circuitry
Output impedance depends on the internal headphone circuit
The output is not intended to replace a calibrated laboratory function generator
Important Safety Note

The 3.5 mm connector is an audio output.

Do not apply external voltage to the Cardputer audio output.

Always verify voltage levels and grounding before connecting the Cardputer ADV to an electronic circuit.

For oscilloscope measurements, a high-impedance input is recommended whenever possible.

Never connect the Cardputer audio output directly to a circuit containing an unknown or potentially dangerous voltage.

Planned Improvements

Future versions may include:

Fine frequency adjustment
Frequency presets
Improved amplitude calibration
Vpp voltage estimation
RMS voltage estimation
Improved pink noise algorithm
Improved anti-aliasing
PolyBLEP square wave generation
Improved high-frequency triangle waveform
Frequency sweep generator
Automatic sweep mode
Burst mode
Duty-cycle control
User presets
Calibration menu
Spectrum visualization
Improved waveform graphics
Battery level indicator
Output clipping indicator
Frequency calibration
Improved output level calibration
Project Philosophy

The main objective of this project is to keep the hardware extremely compact and portable.

The entire function generator should remain inside the Cardputer ADV without requiring:

External DAC modules
Operational amplifiers
External displays
Additional PCBs
External control hardware
Additional power supplies

The project prioritizes:

Portability + Simplicity + Practicality

rather than laboratory-grade precision.

Contributing

Contributions are welcome.

Possible contributions include:

Bug fixes
Waveform improvements
Audio-generation improvements
User-interface improvements
Cardputer ADV compatibility fixes
Calibration routines
Documentation improvements
Signal-quality improvements
New generator functions

If you find a problem, please open an Issue and include:

Cardputer model
M5Cardputer library version
M5Unified version
Arduino IDE version
Compilation error, if applicable
Observed behavior
Expected behavior
License

This project is licensed under the MIT License.

See the license file included in this repository for details.

Disclaimer

This project is intended for educational, experimental, electronics-development, and hobby purposes.

It is not a calibrated laboratory instrument.

Use the project only within the electrical limits of the M5Stack Cardputer ADV hardware.

The author is not responsible for damage caused by incorrect connections, excessive voltage, short circuits, improper grounding, or misuse of the audio output.
