/*
  Cardputer ADV - Gerador de Funcoes pela saida P2 - v1.03
  -------------------------------------------------
  Hardware: M5Stack Cardputer ADV
  Saida: conector de fones P2 de 3,5 mm

  Controles:
    1 = Senoide
    2 = Quadrada
    3 = Triangular
    4 = Ruido branco
    5 = Ruido rosa
    W = Proxima forma de onda
    F = Digitar frequencia / corte do ruido (10 a 20000 Hz)
    A = Digitar amplitude (0 a 100 %)
    O = Digitar offset digital (-100 a +100 %)
    ESPACO = Liga/desliga a saida
    ENTER = Confirma valor
    ESC = Cancela edicao
    BACKSPACE = Apaga caractere

  Observacao:
    O offset e aplicado digitalmente nas amostras, mas a saida de audio pode
    bloquear ou reduzir componente DC. Portanto, ele e experimental e nao
    equivale a um offset DC calibrado de gerador de bancada.
*/

#include <M5Cardputer.h>
#include <M5GFX.h>
#include <math.h>
#include <ctype.h>

// -----------------------------------------------------------------------------
// Configuracoes principais
// -----------------------------------------------------------------------------

static constexpr uint32_t AUDIO_SAMPLE_RATE = 96000;
static constexpr uint8_t AUDIO_CHANNEL = 0;
static constexpr size_t TONE_LUT_SIZE = 32;
static constexpr size_t NOISE_BUFFER_SIZE = 32768;

// Comeca com nivel baixo para proteger fones e equipamentos conectados.
static constexpr int START_AMPLITUDE_PERCENT = 20;

// -----------------------------------------------------------------------------
// Tipos e estado geral
// -----------------------------------------------------------------------------

enum class Waveform : uint8_t {
  SINE = 0,
  SQUARE,
  TRIANGLE,
  WHITE_NOISE,
  PINK_NOISE
};

enum class EditMode : uint8_t {
  NONE = 0,
  FREQUENCY,
  AMPLITUDE,
  OFFSET
};

M5Canvas screenCanvas(&M5Cardputer.Display);

Waveform waveform = Waveform::SINE;
EditMode editMode = EditMode::NONE;

float frequencyHz = 1000.0f;
int amplitudePercent = START_AMPLITUDE_PERCENT;
int offsetPercent = 0;

bool outputEnabled = false;
bool screenDirty = true;
bool valueError = false;

String editBuffer;
String statusMessage = "ESPACO: LIGAR";

uint8_t toneLut[TONE_LUT_SIZE];
uint8_t noiseBuffer[NOISE_BUFFER_SIZE];

// -----------------------------------------------------------------------------
// Utilitarios
// -----------------------------------------------------------------------------

float clampFloat(float value, float minimum, float maximum) {
  if (value < minimum) return minimum;
  if (value > maximum) return maximum;
  return value;
}

int clampInt(int value, int minimum, int maximum) {
  if (value < minimum) return minimum;
  if (value > maximum) return maximum;
  return value;
}

const char* waveformName(Waveform type) {
  switch (type) {
    case Waveform::SINE:        return "SENOIDE";
    case Waveform::SQUARE:      return "QUADRADA";
    case Waveform::TRIANGLE:    return "TRIANGULAR";
    case Waveform::WHITE_NOISE: return "RUIDO BRANCO";
    case Waveform::PINK_NOISE:  return "RUIDO ROSA";
  }
  return "DESCONHECIDA";
}

bool isNoiseMode() {
  return waveform == Waveform::WHITE_NOISE ||
         waveform == Waveform::PINK_NOISE;
}

bool willClip() {
  return amplitudePercent + abs(offsetPercent) > 100;
}

uint32_t xorshift32(uint32_t& state) {
  state ^= state << 13;
  state ^= state >> 17;
  state ^= state << 5;
  return state;
}

float randomBipolar(uint32_t& state) {
  const uint32_t value = xorshift32(state);
  return (static_cast<float>(value) / 2147483647.5f) - 1.0f;
}

uint8_t normalizedToUnsigned8(float normalized) {
  normalized = clampFloat(normalized, -1.0f, 1.0f);
  int sample = static_cast<int>(lroundf(128.0f + normalized * 127.0f));
  return static_cast<uint8_t>(clampInt(sample, 0, 255));
}

// -----------------------------------------------------------------------------
// Geracao do audio
// -----------------------------------------------------------------------------

void buildToneLut() {
  const float amplitude = amplitudePercent / 100.0f;
  const float offset = offsetPercent / 100.0f;

  for (size_t i = 0; i < TONE_LUT_SIZE; ++i) {
    const float phase = static_cast<float>(i) /
                        static_cast<float>(TONE_LUT_SIZE);

    float wave = 0.0f;

    switch (waveform) {
      case Waveform::SINE:
        wave = sinf(2.0f * PI * phase);
        break;

      case Waveform::SQUARE:
        wave = phase < 0.5f ? 1.0f : -1.0f;
        break;

      case Waveform::TRIANGLE:
        wave = 1.0f - 4.0f * fabsf(phase - 0.5f);
        break;

      default:
        wave = 0.0f;
        break;
    }

    toneLut[i] = normalizedToUnsigned8(wave * amplitude + offset);
  }
}

void buildNoiseBuffer() {
  const float amplitude = amplitudePercent / 100.0f;
  const float offset = offsetPercent / 100.0f;

  // A frequencia selecionada funciona como corte passa-baixas para o ruido.
  const float cutoff = clampFloat(frequencyHz, 10.0f, 20000.0f);
  const float lowPassAlpha =
      1.0f - expf(-2.0f * PI * cutoff / AUDIO_SAMPLE_RATE);

  uint32_t rng = 0xA5C31F27u ^ micros();
  float filteredNoise = 0.0f;

  // Filtro de ruido rosa de Paul Kellet, adaptado para esta aplicacao.
  float b0 = 0.0f;
  float b1 = 0.0f;
  float b2 = 0.0f;
  float b3 = 0.0f;
  float b4 = 0.0f;
  float b5 = 0.0f;
  float b6 = 0.0f;

  for (size_t i = 0; i < NOISE_BUFFER_SIZE; ++i) {
    const float white = randomBipolar(rng);
    float source = white;

    if (waveform == Waveform::PINK_NOISE) {
      b0 = 0.99886f * b0 + white * 0.0555179f;
      b1 = 0.99332f * b1 + white * 0.0750759f;
      b2 = 0.96900f * b2 + white * 0.1538520f;
      b3 = 0.86650f * b3 + white * 0.3104856f;
      b4 = 0.55000f * b4 + white * 0.5329522f;
      b5 = -0.7616f * b5 - white * 0.0168980f;

      source = (b0 + b1 + b2 + b3 + b4 + b5 + b6 +
                white * 0.5362f) * 0.11f;

      b6 = white * 0.115926f;
      source = clampFloat(source, -1.0f, 1.0f);
    }

    // Limita a banda do ruido pela frequencia digitada.
    filteredNoise += lowPassAlpha * (source - filteredNoise);

    noiseBuffer[i] = normalizedToUnsigned8(
        filteredNoise * amplitude + offset
    );
  }
}

void stopOutput() {
  M5Cardputer.Speaker.stop(AUDIO_CHANNEL);
  outputEnabled = false;
  statusMessage = "SAIDA DESLIGADA";
  screenDirty = true;
}

void startOutput() {
  M5Cardputer.Speaker.stop(AUDIO_CHANNEL);

  bool started = false;

  if (isNoiseMode()) {
    buildNoiseBuffer();

    started = M5Cardputer.Speaker.playRaw(
        noiseBuffer,
        NOISE_BUFFER_SIZE,
        AUDIO_SAMPLE_RATE,
        false,          // mono
        UINT32_MAX,     // repetir continuamente
        AUDIO_CHANNEL,
        true            // interromper som anterior
    );
  } else {
    buildToneLut();

    started = M5Cardputer.Speaker.tone(
        frequencyHz,
        UINT32_MAX,     // tocar continuamente
        AUDIO_CHANNEL,
        true,           // interromper som anterior
        toneLut,
        TONE_LUT_SIZE,
        false           // mono
    );
  }

  outputEnabled = started;
  statusMessage = started ? "SAIDA ATIVA" : "ERRO AO INICIAR AUDIO";
  screenDirty = true;
}

void restartOutputIfNeeded() {
  if (outputEnabled) {
    startOutput();
  }
}

void toggleOutput() {
  if (outputEnabled) {
    stopOutput();
  } else {
    startOutput();
  }
}

// -----------------------------------------------------------------------------
// Desenho da interface sem cintilacao
// -----------------------------------------------------------------------------

float previewNoise(uint32_t& state, bool pink, float& pinkState) {
  const float white = randomBipolar(state);

  if (!pink) {
    return white;
  }

  // Apenas para a representacao visual estavel na tela.
  pinkState = 0.88f * pinkState + 0.12f * white;
  return clampFloat(pinkState * 2.8f, -1.0f, 1.0f);
}

void drawWavePreview() {
  const int graphX = 4;
  const int graphY = 4;
  const int graphW = 232;
  const int graphH = 66;
  const int centerY = graphY + graphH / 2;
  const int waveHeight = 25;

  const uint16_t pink = screenCanvas.color565(255, 55, 175);
  const uint16_t darkPink = screenCanvas.color565(95, 18, 62);
  const uint16_t grid = screenCanvas.color565(48, 48, 54);

  screenCanvas.drawRoundRect(graphX, graphY, graphW, graphH, 5, darkPink);
  screenCanvas.drawFastHLine(graphX + 4, centerY, graphW - 8, grid);

  for (int x = graphX + 46; x < graphX + graphW - 1; x += 46) {
    screenCanvas.drawFastVLine(x, graphY + 4, graphH - 8, grid);
  }

  const float amplitude = amplitudePercent / 100.0f;
  const float offset = offsetPercent / 100.0f;

  int previousY = centerY;
  uint32_t previewRng = 0x13579BDFu;
  float pinkState = 0.0f;

  for (int x = graphX + 5; x < graphX + graphW - 5; ++x) {
    const float position = static_cast<float>(x - graphX - 5) /
                           static_cast<float>(graphW - 10);
    const float phase = position * 3.0f;
    const float cycle = phase - floorf(phase);

    float wave = 0.0f;

    switch (waveform) {
      case Waveform::SINE:
        wave = sinf(2.0f * PI * phase);
        break;

      case Waveform::SQUARE:
        wave = cycle < 0.5f ? 1.0f : -1.0f;
        break;

      case Waveform::TRIANGLE:
        wave = 1.0f - 4.0f * fabsf(cycle - 0.5f);
        break;

      case Waveform::WHITE_NOISE:
        wave = previewNoise(previewRng, false, pinkState);
        break;

      case Waveform::PINK_NOISE:
        wave = previewNoise(previewRng, true, pinkState);
        break;
    }

    const float displayed = clampFloat(
        wave * amplitude + offset,
        -1.0f,
        1.0f
    );

    const int currentY = centerY -
                         static_cast<int>(lroundf(displayed * waveHeight));

    if (x > graphX + 5) {
      screenCanvas.drawLine(x - 1, previousY, x, currentY, pink);
    }

    previousY = currentY;
  }
}

void drawInterface() {
  const uint16_t background = TFT_BLACK;
  const uint16_t white = TFT_WHITE;
  const uint16_t pink = screenCanvas.color565(255, 55, 175);
  const uint16_t green = screenCanvas.color565(50, 230, 110);
  const uint16_t red = screenCanvas.color565(245, 75, 80);
  const uint16_t amber = screenCanvas.color565(255, 185, 45);
  const uint16_t muted = screenCanvas.color565(170, 170, 180);
  const uint16_t editBackground = screenCanvas.color565(80, 15, 52);

  screenCanvas.fillSprite(background);
  screenCanvas.setTextSize(1);
  screenCanvas.setTextDatum(TL_DATUM);
  screenCanvas.setTextWrap(false);

  drawWavePreview();

  screenCanvas.setTextColor(pink, background);
  screenCanvas.setCursor(6, 74);
  screenCanvas.printf("%d  %s", static_cast<int>(waveform) + 1,
                      waveformName(waveform));

  screenCanvas.setTextColor(outputEnabled ? green : red, background);
  screenCanvas.setCursor(174, 74);
  screenCanvas.printf(outputEnabled ? "[ ON ]" : "[OFF ]");

  screenCanvas.setTextColor(white, background);
  screenCanvas.setCursor(6, 88);

  if (isNoiseMode()) {
    screenCanvas.printf("CORTE: %.1f Hz", frequencyHz);
  } else {
    screenCanvas.printf("FREQ.: %.1f Hz", frequencyHz);
  }

  screenCanvas.setCursor(6, 102);
  screenCanvas.printf("AMPL.: %d%%", amplitudePercent);

  screenCanvas.setCursor(116, 102);
  screenCanvas.printf("OFFSET: %+d%%", offsetPercent);

  if (willClip()) {
    screenCanvas.setTextColor(amber, background);
    screenCanvas.setCursor(202, 102);
    screenCanvas.print("CLIP");
  }

  if (editMode != EditMode::NONE) {
    screenCanvas.fillRoundRect(3, 115, 234, 17, 4, editBackground);
    screenCanvas.setTextColor(white, editBackground);
    screenCanvas.setCursor(7, 119);

    switch (editMode) {
      case EditMode::FREQUENCY:
        screenCanvas.printf("FREQ> %s", editBuffer.c_str());
        break;

      case EditMode::AMPLITUDE:
        screenCanvas.printf("AMPL> %s", editBuffer.c_str());
        break;

      case EditMode::OFFSET:
        screenCanvas.printf("OFFS> %s", editBuffer.c_str());
        break;

      default:
        break;
    }

    if (valueError) {
      screenCanvas.setTextColor(amber, editBackground);
      screenCanvas.setCursor(184, 119);
      screenCanvas.print("INVALIDO");
    }
  } else {
    screenCanvas.setTextColor(muted, background);
    screenCanvas.setCursor(6, 118);
    screenCanvas.print("F/FREQ A/AMPL O/OFF W/ONDA ESPACO/ON");
  }

  // Toda a tela pronta e enviada de uma unica vez: sem cintilacao.
  screenCanvas.pushSprite(0, 0);
  screenDirty = false;
}

// -----------------------------------------------------------------------------
// Edicao de valores
// -----------------------------------------------------------------------------

void beginEdit(EditMode mode) {
  editMode = mode;
  editBuffer = "";
  valueError = false;
  screenDirty = true;
}

void cancelEdit() {
  editMode = EditMode::NONE;
  editBuffer = "";
  valueError = false;
  statusMessage = "EDICAO CANCELADA";
  screenDirty = true;
}

void commitEdit() {
  if (editBuffer.length() == 0 || editBuffer == "-" || editBuffer == ".") {
    valueError = true;
    screenDirty = true;
    return;
  }

  const float enteredValue = editBuffer.toFloat();
  bool valid = true;

  switch (editMode) {
    case EditMode::FREQUENCY:
      if (enteredValue < 10.0f || enteredValue > 20000.0f) {
        valid = false;
      } else {
        frequencyHz = enteredValue;
      }
      break;

    case EditMode::AMPLITUDE:
      if (enteredValue < 0.0f || enteredValue > 100.0f) {
        valid = false;
      } else {
        amplitudePercent = static_cast<int>(lroundf(enteredValue));
      }
      break;

    case EditMode::OFFSET:
      if (enteredValue < -100.0f || enteredValue > 100.0f) {
        valid = false;
      } else {
        offsetPercent = static_cast<int>(lroundf(enteredValue));
      }
      break;

    default:
      valid = false;
      break;
  }

  if (!valid) {
    valueError = true;
    screenDirty = true;
    return;
  }

  editMode = EditMode::NONE;
  editBuffer = "";
  valueError = false;
  statusMessage = "VALOR ATUALIZADO";
  screenDirty = true;
  restartOutputIfNeeded();
}

void appendEditCharacter(char character) {
  if (editBuffer.length() >= 10) return;

  if (character >= '0' && character <= '9') {
    editBuffer += character;
    valueError = false;
    screenDirty = true;
    return;
  }

  if (character == '.' && editMode == EditMode::FREQUENCY &&
      editBuffer.indexOf('.') < 0) {
    if (editBuffer.length() == 0) editBuffer = "0";
    editBuffer += '.';
    valueError = false;
    screenDirty = true;
    return;
  }

  if (character == '-' && editMode == EditMode::OFFSET &&
      editBuffer.length() == 0) {
    editBuffer += '-';
    valueError = false;
    screenDirty = true;
  }
}

void removeEditCharacter() {
  if (editBuffer.length() > 0) {
    editBuffer.remove(editBuffer.length() - 1);
    valueError = false;
    screenDirty = true;
  }
}

// -----------------------------------------------------------------------------
// Teclado
// -----------------------------------------------------------------------------

void selectWaveform(Waveform newWaveform) {
  waveform = newWaveform;
  statusMessage = waveformName(waveform);
  screenDirty = true;
  restartOutputIfNeeded();
}

void nextWaveform() {
  uint8_t next = static_cast<uint8_t>(waveform) + 1;
  if (next > static_cast<uint8_t>(Waveform::PINK_NOISE)) next = 0;
  selectWaveform(static_cast<Waveform>(next));
}

void processNormalCharacter(char character) {
  const char key = static_cast<char>(tolower(static_cast<unsigned char>(character)));

  switch (key) {
    case '1': selectWaveform(Waveform::SINE); break;
    case '2': selectWaveform(Waveform::SQUARE); break;
    case '3': selectWaveform(Waveform::TRIANGLE); break;
    case '4': selectWaveform(Waveform::WHITE_NOISE); break;
    case '5': selectWaveform(Waveform::PINK_NOISE); break;
    case 'w': nextWaveform(); break;
    case 'f': beginEdit(EditMode::FREQUENCY); break;
    case 'a': beginEdit(EditMode::AMPLITUDE); break;
    case 'o': beginEdit(EditMode::OFFSET); break;
    default: break;
  }
}

// Codigos HID USB usados diretamente para manter compatibilidade entre
// versoes antigas e novas da biblioteca M5Cardputer.
static constexpr uint8_t HID_ESC       = 0x29;
static constexpr uint8_t HID_BACKSPACE = 0x2A;
static constexpr uint8_t HID_DELETE    = 0x4C;

bool containsHidKey(const Keyboard_Class::KeysState& keys, uint8_t hidCode) {
  for (uint8_t code : keys.hid_keys) {
    if (code == hidCode) return true;
  }
  return false;
}

bool containsTypedCharacter(const Keyboard_Class::KeysState& keys,
                            char wanted) {
  for (char character : keys.word) {
    if (character == wanted) return true;
  }
  return false;
}

bool escWasPressed(const Keyboard_Class::KeysState& keys) {
  // Biblioteca nova: Fn + tecla ` gera o codigo HID de ESC.
  if (containsHidKey(keys, HID_ESC)) return true;

  // Biblioteca antiga: ela reconhece Fn, mas ainda entrega a tecla ` em word.
  return keys.fn &&
         (containsTypedCharacter(keys, '`') ||
          containsTypedCharacter(keys, '~'));
}

bool eraseWasPressed(const Keyboard_Class::KeysState& keys) {
  // Funciona tanto para BACKSPACE fisico quanto para Fn+BACKSPACE/DELETE.
  // keys.del e mantido porque nas bibliotecas antigas o BACKSPACE era
  // armazenado nesse campo.
  return keys.del ||
         containsHidKey(keys, HID_BACKSPACE) ||
         containsHidKey(keys, HID_DELETE);
}

void handleKeyboard() {
  if (!M5Cardputer.Keyboard.isChange() ||
      !M5Cardputer.Keyboard.isPressed()) {
    return;
  }

  Keyboard_Class::KeysState keys = M5Cardputer.Keyboard.keysState();

  if (editMode != EditMode::NONE) {
    if (escWasPressed(keys)) {
      cancelEdit();
      return;
    }

    if (keys.enter) {
      commitEdit();
      return;
    }

    if (eraseWasPressed(keys)) {
      removeEditCharacter();
      return;
    }

    for (char character : keys.word) {
      // Evita inserir o caractere ` quando ele foi usado junto com Fn para ESC.
      if (!(keys.fn && (character == '`' || character == '~'))) {
        appendEditCharacter(character);
      }
    }

    return;
  }

  if (keys.space) {
    toggleOutput();
    return;
  }

  for (char character : keys.word) {
    if (character != ' ') {
      processNormalCharacter(character);
    }
  }
}

// -----------------------------------------------------------------------------
// Arduino
// -----------------------------------------------------------------------------

void setup() {
  auto config = M5.config();
  config.clear_display = true;

  M5Cardputer.begin(config, true);

  M5Cardputer.Display.setRotation(1);
  M5Cardputer.Display.fillScreen(TFT_BLACK);

  screenCanvas.setColorDepth(16);
  screenCanvas.createSprite(
      M5Cardputer.Display.width(),
      M5Cardputer.Display.height()
  );

  // Configura o codec/saida de audio para 96 kHz.
  auto speakerConfig = M5Cardputer.Speaker.config();
  speakerConfig.sample_rate = AUDIO_SAMPLE_RATE;
  speakerConfig.stereo = false;
  speakerConfig.dma_buf_len = 256;
  speakerConfig.dma_buf_count = 8;

  M5Cardputer.Speaker.config(speakerConfig);
  M5Cardputer.Speaker.begin();
  M5Cardputer.Speaker.setVolume(255);
  M5Cardputer.Speaker.setAllChannelVolume(255);
  M5Cardputer.Speaker.stop();

  statusMessage = "PRONTO - ESPACO PARA LIGAR";
  screenDirty = true;
  drawInterface();
}

void loop() {
  M5Cardputer.update();
  handleKeyboard();

  if (screenDirty) {
    drawInterface();
  }

  // Nao redesenha a tela continuamente. O audio toca em tarefa interna.
  delay(5);
}
