// SmartClock DEKAD — V36.8.5 — revisão meteorológica sobre V36.8.2
// Base: V35.4.13. V36.1: correção do termo P2 na compensação de pressão do BME280.
// V36.6.4: cálculo da idade histórica corrigido; fallback de tendências 3H/6H.
// V36.6.9: calibração provisória da bateria e limites do ícone revistos.
// V36.7.1: critérios sazonais revistos; mantém mudança automática da hora.
// V36.7.2: reutiliza o índice Z já calculado na classificação de HOJE; evita recálculo redundante.
// V36.8.0: histerese suave e independente nas direções 3H/6H; restantes funções preservadas.
 // Mantém a interface, os ícones e o sono 00:00-06:00 da versão funcional.
// Mantém a lógica meteorológica, BME280, histórico, Zambretti e deep sleep.
// Base: V34.3.6 auditada. Mantém histórico noturno, previsão e Zambretti sem alteração de fórmula,
// com tendência coerente ao nível do mar e BME280 em Forced Mode.
// NÃO inclui Internet/API. Mantém os 3 ícones meteorológicos existentes.

#include <Arduino.h>
#include <Wire.h>
#include <EEPROM.h>
#include <Adafruit_GFX.h>
#include <Adafruit_PCD8544.h>
#include <RTClib.h>
#include <avr/pgmspace.h>
#include <avr/sleep.h>
const unsigned char IconClear[] PROGMEM = {
  0x01, 0x80, 0x21, 0x82, 0x61, 0x86, 0x18, 0x0C, 0x1B, 0xC8, 0x06, 0x60, 0x0C, 0x30, 0xE8, 0x17,
  0xE8, 0x17, 0x0C, 0x30, 0x06, 0x60, 0x1B, 0xD8, 0x18, 0x18, 0x61, 0x86, 0x21, 0x84, 0x01, 0x80
};
const unsigned char IconCloudy[] PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0xBC, 0x01, 0x16, 0x1F, 0xE4, 0x11, 0xA1, 0x21, 0x11,
  0x60, 0x7E, 0x90, 0x04, 0x80, 0x04, 0xC0, 0x08, 0x7F, 0xF8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};
uint16_t pressaoAtual = 0;
int16_t temperaturaAtual10 = 0;

const unsigned char IconRainy[] PROGMEM = {
  0x06, 0x00, 0x19, 0xF8, 0x10, 0x88, 0x21, 0x84, 0x70, 0x1E, 0x98, 0x01, 0x80, 0x01, 0xC0, 0x03,
  0x7F, 0xFE, 0x00, 0x00, 0x12, 0x26, 0x66, 0x6C, 0x6C, 0xD8, 0x81, 0xB0, 0x83, 0x20, 0x06, 0x00
};
struct BMECal {
  uint16_t T1; int16_t T2, T3;
  uint16_t P1; int16_t P2, P3, P4, P5, P6, P7, P8, P9;
} bmeCal;

int32_t bmeTfine = 0;

uint8_t bmeAddr = 0;

bool bmeRead(uint8_t reg, uint8_t *buf, uint8_t n) {
  Wire.beginTransmission(bmeAddr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(bmeAddr, n) != n) return false;
  for (uint8_t i = 0; i < n; i++) buf[i] = Wire.read();
  return true;
}

// Leitura de um registo reutiliza a rotina comum de leitura I2C.
bool bmeRead8(uint8_t reg, uint8_t &v) {
  return bmeRead(reg, &v, 1);
}

void bmeWrite(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(bmeAddr);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

uint16_t bmeU16(uint8_t a, uint8_t b) {
  return (uint16_t)b << 8 | a;
}

int16_t bmeS16(uint8_t a, uint8_t b) {
  return (int16_t)((uint16_t)b << 8 | a);
}

bool bmeInit(uint8_t addr) {
  bmeAddr = addr;
  uint8_t id;
  if (!bmeRead8(0xD0, id) || id != 0x60) return false;

  uint8_t c[24];
  if (!bmeRead(0x88, c, 24)) return false;

  bmeCal.T1 = bmeU16(c[0], c[1]);
  bmeCal.T2 = bmeS16(c[2], c[3]);
  bmeCal.T3 = bmeS16(c[4], c[5]);
  bmeCal.P1 = bmeU16(c[6], c[7]);
  bmeCal.P2 = bmeS16(c[8], c[9]);
  bmeCal.P3 = bmeS16(c[10], c[11]);
  bmeCal.P4 = bmeS16(c[12], c[13]);
  bmeCal.P5 = bmeS16(c[14], c[15]);
  bmeCal.P6 = bmeS16(c[16], c[17]);
  bmeCal.P7 = bmeS16(c[18], c[19]);
  bmeCal.P8 = bmeS16(c[20], c[21]);
  bmeCal.P9 = bmeS16(c[22], c[23]);

  bmeWrite(0xF5, 0x08); // filtro de pressão ×4
  bmeWrite(0xF4, 0x00); // sleep: só acorda para uma medição forçada
  delay(2);
  return true;
}

bool bmeMedirForcado() {
  // T x1 + P x1 + Forced Mode; depois da medição o BME280 regressa a Sleep.
  bmeWrite(0xF4, 0x25);
  delay(12);
  return true;
}

bool bmeReadValues() {
  uint8_t d[6];
  if (!bmeRead(0xF7, d, 6)) return false;

  int32_t adcP = ((int32_t)d[0] << 12) | ((int32_t)d[1] << 4) | (d[2] >> 4);
  int32_t adcT = ((int32_t)d[3] << 12) | ((int32_t)d[4] << 4) | (d[5] >> 4);

  // Compensação Bosch BME280: temperatura + pressão.
    int32_t var1 = ((((adcT >> 3) - ((int32_t)bmeCal.T1 << 1))) * bmeCal.T2) >> 11;
  int32_t var2 = (((((adcT >> 4) - bmeCal.T1) * ((adcT >> 4) - bmeCal.T1)) >> 12) * bmeCal.T3) >> 14;
  bmeTfine = var1 + var2;
  int32_t t100 = (bmeTfine * 5L + 128L) >> 8;
  temperaturaAtual10 = (int16_t)((t100 >= 0 ? t100 + 5 : t100 - 5) / 10);

  int64_t p1 = bmeTfine - 128000;
  int64_t p2 = p1 * p1 * bmeCal.P6;
  p2 += (p1 * bmeCal.P5) << 17;
  p2 += ((int64_t)bmeCal.P4) << 35;
  p1 = ((p1 * p1 * bmeCal.P3) >> 8) + ((p1 * bmeCal.P2) << 12);
  p1 = (((int64_t)1 << 47) + p1) * bmeCal.P1 >> 33;
  if (p1 == 0) return false;

  int64_t pp = 1048576 - adcP;
  pp = (((pp << 31) - p2) * 3125) / p1;
  p1 = ((int64_t)bmeCal.P9 * (pp >> 13) * (pp >> 13)) >> 25;
  p2 = ((int64_t)bmeCal.P8 * pp) >> 19;
  pp = ((pp + p1 + p2) >> 8) + ((int64_t)bmeCal.P7 << 4);
  // Pressão em décimos de hPa, sem float.
  // pp/25600 = hPa; multiplicando por 10 => pp/2560.
  // O arredondamento mantém a mesma resolução da versão anterior.
  pressaoAtual = (uint16_t)((pp + 1280) / 2560);
  return true;
}

#define LCD_RST    8
#define LCD_DC     9
#define LCD_CE     10
#define LCD_DIN    11
#define LCD_CLK    13
#define LCD_LIGHT  6
Adafruit_PCD8544 display(
  LCD_CLK, LCD_DIN, LCD_DC, LCD_CE, LCD_RST
);
#define BUZZER_PIN 5
#define BTN_UP     2
#define BTN_DOWN   3
#define BTN_MENU   4
#define BATTERY_PIN  A1
bool bmeOK = false;
uint16_t pressaoNivelMarAtual = 0; // pressão reduzida ao nível do mar

// V35 — backlight com brilho fixo.
// V34 — histórico temporal da pressão. Cada amostra guarda pressão +
// minuto RTC, para que 3 h/6 h continuem a ser reais mesmo atravessando
// o período de Deep Sleep nocturno.
const byte METEO_HISTORICO = 21; // 7h de histórico, com leituras a cada 20 minutos
struct MeteoAmostra {
  uint16_t pressao; // décimos de hPa
  uint16_t minuto;  // minutos Unix modulo 65536 (~45 dias)
};
MeteoAmostra historicoMeteo[METEO_HISTORICO];
byte indiceHistorico = 0;
byte numeroHistorico = 0;

// DIAG compacto: observação de amostras; não altera previsões.
bool diagTem3 = false;
bool diagTem6 = false;
uint16_t diagIdade3 = 0;
uint16_t diagIdade6 = 0;
uint16_t diagPressao3 = 0;
uint16_t diagPressao6 = 0;
int16_t tendencia3h = -32768;
int16_t tendencia6h = -32768;
// V36.8.0 — memória independente da direção de cada janela.
// 0=EST, 1=SUB, 2=DESC. Reinicia em EST após arranque/reset.
byte direcaoHisterese3h = 0;
byte direcaoHisterese6h = 0;
// V36.8.5 — confirmação de INST: 3 avaliações válidas consecutivas.
// As avaliações decorrem normalmente de 20 em 20 minutos (40 min entre
// a primeira e a terceira). Zero reinicia a confirmação.
byte confirmacoesInst = 0;
// Estado inicial conservador: céu aberto. O estado só muda quando
// a tendência acumulada fornece evidência suficiente.
byte estadoHoje = 0;
byte estadoAmanha = 0;
bool previsaoHojeValida = false;
bool previsaoAmanhaValida = false;

// -------------------- SERVICE / DIAGNÓSTICO ----------------
// Valores brutos usados pelo cálculo, sem alterar a fórmula Zambretti.
byte zambrettiIndiceAtual = 0;
byte direcaoZambretti = 0; // 0=EST, 1=SUB, 2=DESC

unsigned long ultimaLeituraMeteo = 0;
const unsigned long INTERVALO_METEO = 1200000UL; // 20 minutos

// Altitude aproximada da zona de Póvoa de Santa Iria / VFX.
// O Zambretti trabalha com pressão reduzida ao nível do mar.
#define ALTITUDE_METROS 80.0

RTC_DS3231 rtc;
bool rtcOK = false;
bool alarmeLigado = true;
byte alarmeHora = 7;
byte alarmeMinuto = 0;
bool alarmeDisparadoHoje = false;
uint16_t diaAlarmeExecutado = 0; // dia do ano em que o alarme já tocou
#define BRILHO_FIXO 35
int brilhoAtual = BRILHO_FIXO;
bool backlightLigado = false;
unsigned long backlightAte = 0;
const unsigned long BACKLIGHT_TIMEOUT = 10000UL;

// Deep Sleep nocturno: 00:00 -> 06:00, sem medição intermédia.
// DS3231 SQW/INT ligado ao D7; botoes D2/D3/D4 tambem acordam o ATmega.
#define RTC_SQW_PIN 7

// FREQUENCIA DO BUZZER — ajustar aqui
const unsigned int FREQUENCIA_ALARME = 2000;
volatile bool wakePorBotao = false;
volatile bool wakePorRTC = false;
uint16_t batteryVoltage = 0;
unsigned long ultimaLeituraBateria = 0;
const unsigned long INTERVALO_BATERIA = 900000UL; // 15 minutos
#define BATTERY_FACTOR 1.532
// Correção provisória calibrada a partir da referência 4,20 V vs. leitura anterior 4,29 V.
// Revalidar quando a tensão voltar a ser visível na página de serviço.
#define BATTERY_CAL_NUM 979UL
#define BATTERY_CAL_DEN 1000UL
#define BATTERY_MAX_MV 4200U
const byte EEPROM_MAGIC = 0x5A;
const int EEPROM_ADDR = 0;
struct AlarmData {
  byte magic;
  byte ligado;
  byte hora;
  byte minuto;
};
void guardarAlarmeEEPROM() {
  alarmeDisparadoHoje = false;
  AlarmData d;
  d.magic = EEPROM_MAGIC;
  d.ligado = alarmeLigado ? 1 : 0;
  d.hora = alarmeHora;
  d.minuto = alarmeMinuto;
  EEPROM.put(EEPROM_ADDR, d);
}
void carregarAlarmeEEPROM() {
  AlarmData d;
  EEPROM.get(EEPROM_ADDR, d);
  if (d.magic != EEPROM_MAGIC ||
      d.hora > 23 ||
      d.minuto > 59) {
    alarmeLigado = false;
    alarmeHora = 7;
    alarmeMinuto = 0;
    guardarAlarmeEEPROM();
    return;
  }
  alarmeLigado = d.ligado != 0;
  alarmeHora = d.hora;
  alarmeMinuto = d.minuto;
}
enum Tela {
  TELA_PRINCIPAL,
  TELA_MENU_PRINCIPAL,
  TELA_PREVISAO,
  TELA_MENU_RELOGIO,
  TELA_EDIT_HORA,
  TELA_EDIT_MIN,
  TELA_EDIT_DATA,
  TELA_MENU_ALARME,
  TELA_EDIT_ALARME_ESTADO,
  TELA_EDIT_ALARME_HORA,
  TELA_EDIT_ALARME_MIN,
  TELA_SERVICE_1,
  TELA_SERVICE_2,
  };
Tela telaAtual = TELA_PRINCIPAL;
byte menuIndex = 0;
bool rotacaoAutomatica = true;
unsigned long ultimaRotacao = 0;
const unsigned long INTERVALO_ROTACAO = 10000UL;
const byte NUM_MENU_PRINCIPAL = 5;
const byte NUM_MENU_RELOGIO = 4;
const byte NUM_MENU_ALARME = 4;
byte ajusteHora = 0;
byte ajusteMinuto = 0;
byte ajusteDia = 1;
byte ajusteMes = 1;
int ajusteAno = 2026;
byte campoData = 0; // 0=dia, 1=mes, 2=ano
bool estadoAnteriorUP = HIGH;
bool estadoAnteriorDOWN = HIGH;
bool estadoAnteriorMENU = HIGH;
bool menuPremido = false;
unsigned long inicioPressaoMenu = 0;
uint16_t lerBateria();
void desenharSolMini(int x, int y);
void desenharSol(int x, int y);
void desenharNuvemParcial(int x, int y);
void desenharSino(int x, int y);
void desenharBateria(uint16_t tensao);
void backlightAtivar();
void atualizarBacklight();
void desenharPrincipal();
void desenharMenuPrincipal();
void desenharPrevisao();
void imprimirDiaSemana(byte diaSemana);
const char* imprimirDiaSemanaTexto(byte diaSemana);
void atualizarRotacao();
void dormirNoite();
bool eNoite();
void prepararWakeRTC();
void configurarWakePCINT();
void desenharMenuRelogio();
void desenharMenuAlarme();
void desenharService(byte pagina);
void desenharEditor(const char* titulo, const char* valor, const char* ajuda);
bool telaPrecisaAtualizar = true;

void processarBotoes();
void botaoUP();
void botaoDOWN();
void botaoMENU();
void bipBotao();
void iniciarAcerto();
void guardarAcerto();
int diasNoMes(int ano, int mes);
void atualizarDiaLimite();
void desenharEditorData();
void iniciarEdicaoAlarme();
void verificarAlarme();
void desenharTelaAtual();
bool lerMeteorologia();
byte condicaoHoje();
uint16_t pressaoNivelMar10() {
  // Aproximacao hidrostática em inteiros para poupar Flash no ATmega328P.
  // Pressão em décimos de hPa; temperaturaAtual10 em décimos de °C.
  if (pressaoAtual == 0) return 0;
  int32_t temp = (int32_t)temperaturaAtual10 + 2732L;
  if (temp <= 0) return pressaoAtual;
  // h/(29.3*T) = h*100 / (293*(temperatura10 + 2732)).
  uint32_t altitude100 = (uint32_t)(ALTITUDE_METROS * 100.0f);
  uint32_t correcao = ((uint32_t)pressaoAtual * altitude100 +
                       (293UL * (uint32_t)temp) / 2UL) /
                      (293UL * (uint32_t)temp);
  uint32_t corrigida = (uint32_t)pressaoAtual + correcao;
  if (corrigida > 65535UL) corrigida = 65535UL;
  return (uint16_t)corrigida;
}

byte calcularZambrettiIndice(byte tendencia, uint16_t pressaoSL10) {
  // Mesma fórmula Zambretti, apenas em aritmética inteira.
  int32_t z1000;
  if (tendencia == 2) z1000 = 127000L - 12L * pressaoSL10;
  else if (tendencia == 1) z1000 = 185000L - 16L * pressaoSL10;
  else z1000 = 144000L - 13L * pressaoSL10;
  int z = (int)((z1000 + 500L) / 1000L);
  if (z < 1) z = 1;
  if (z > 32) z = 32;
  return (byte)z;
}

byte classificarZambrettiEstado(byte tendencia, uint16_t pressaoSL10, byte indiceZPrecalculado = 0) {
  // Se o chamador já calculou o índice Z, reutiliza-o. Zero significa calcular aqui.
  // O índice Z válido está sempre entre 1 e 32.
  int z = indiceZPrecalculado ? indiceZPrecalculado
                              : calcularZambrettiIndice(tendencia, pressaoSL10);

  // V36.8.5 — calendário sazonal com datas fixas no dia 21.
  // Primavera: 21/03 (Z12); Verão: 21/06 (Z14).
  // Outono: 21/09 (Z11); Inverno: 21/12 (Z10).
  // Sem cálculo astronómico. Estados: 0=SOL, 1=NUBL, 2=CHUV.
  // Preserva os três bitmaps e todos os restantes critérios.
  DateTime agoraEstacao = rtcOK ? rtc.now() : DateTime(2000, 1, 1);
  uint16_t dataEstacao = (uint16_t)agoraEstacao.month() * 100
                       + agoraEstacao.day();
  byte limiarSolEstavel;
  if (dataEstacao >= 1221 || dataEstacao < 321)
    limiarSolEstavel = 10; // Inverno: 21/12 a 20/03
  else if (dataEstacao < 621)
    limiarSolEstavel = 12; // Primavera: 21/03 a 20/06
  else if (dataEstacao < 921)
    limiarSolEstavel = 14; // Verão: 21/06 a 20/09
  else
    limiarSolEstavel = 11; // Outono: 21/09 a 20/12

  if (tendencia == 2) {
    if (z <= 4) return 0;
    if (z <= 6) return 1;
    return 2;
  }
  if (tendencia == 1) {
    if (z <= 23) return 0;
    if (z <= 30) return 1;
    return 2;
  }
  // Com pressão estável, SOL exige um índice mais favorável conforme a estação.
  if (z <= limiarSolEstavel) return 0;
  if (z <= 15) return 1;
  return 2;
}

byte classificarZambretti(byte tendencia, uint16_t pressaoSL10) {
  // O chamador atualiza zambrettiIndiceAtual e direcaoZambretti antes desta chamada.
  // Reutiliza o índice já calculado para HOJE, sem repetir a fórmula Zambretti.
  return classificarZambrettiEstado(tendencia, pressaoSL10, zambrettiIndiceAtual);
}

uint16_t minutoMeteoAtual() {
  if (rtcOK) return (uint16_t)(rtc.now().unixtime() / 60UL);
  return (uint16_t)(millis() / 60000UL);
}

bool obterPressaoHistorica(uint16_t agora, uint16_t alvoMin, uint16_t &pressao, uint16_t *idadeEscolhida = nullptr) {
  if (numeroHistorico < 2) return false;

  int16_t melhorErro = 32767;
  bool encontrada = false;
  for (byte i = 0; i < numeroHistorico; i++) {
    // Subtração modular: continua correta quando o contador de minutos
    // uint16_t passa de 65535 para 0. Só aceitamos amostras anteriores
    // e dentro da janela do alvo (+/-30 min).
    uint16_t idade = (uint16_t)(agora - historicoMeteo[i].minuto);
    if (idade == 0 || idade > (uint16_t)(alvoMin + 30)) continue;
    int16_t erro = (int16_t)idade - (int16_t)alvoMin;
    if (erro < 0) erro = -erro;
    if (erro <= 30 && erro < melhorErro) {
      melhorErro = erro;
      pressao = historicoMeteo[i].pressao;
      if (idadeEscolhida != nullptr) *idadeEscolhida = idade;
      encontrada = true;
    }
  }
  return encontrada;
}

// Histerese suave: a direção entra em SUB/DESC a +/-1,7 hPa,
// mas só regressa a EST ao voltar a +/-1,5 hPa.
// A inversão direta exige ultrapassar o limiar oposto de +/-1,7 hPa.
// Valores em décimos de hPa. Não altera as tendências numéricas apresentadas.
byte atualizarDirecaoHisterese(int16_t tendencia, byte direcaoAnterior) {
  if (direcaoAnterior == 1) { // estava a SUBIR
    if (tendencia < -17) return 2;
    if (tendencia <= 15) return 0;
    return 1;
  }
  if (direcaoAnterior == 2) { // estava a DESCER
    if (tendencia > 17) return 1;
    if (tendencia >= -15) return 0;
    return 2;
  }
  if (tendencia > 17) return 1;
  if (tendencia < -17) return 2;
  return 0;
}

void atualizarPrevisoes() {
  if (!bmeOK || pressaoNivelMarAtual == 0) return;

  uint16_t agora = minutoMeteoAtual();
  uint16_t p3 = 0, p6 = 0;
  diagIdade3 = 0;
  diagIdade6 = 0;
  bool tem3 = obterPressaoHistorica(agora, 180, p3, &diagIdade3);
  bool tem6 = obterPressaoHistorica(agora, 360, p6, &diagIdade6);
  diagTem3 = tem3;
  diagTem6 = tem6;
  diagPressao3 = tem3 ? p3 : 0;
  diagPressao6 = tem6 ? p6 : 0;

  tendencia3h = tem3 ? (int16_t)pressaoNivelMarAtual - (int16_t)p3 : -32768;
  tendencia6h = tem6 ? (int16_t)pressaoNivelMarAtual - (int16_t)p6 : -32768;

  // Cada janela atualiza apenas a sua própria memória; sem amostra, conserva-a.
  if (tem3) direcaoHisterese3h = atualizarDirecaoHisterese(tendencia3h, direcaoHisterese3h);
  if (tem6) direcaoHisterese6h = atualizarDirecaoHisterese(tendencia6h, direcaoHisterese6h);

  // INST: exige inversão efetiva entre as direções confirmadas de 6H e 3H.
  // Conta apenas avaliações com ambas as janelas válidas. Uma ausência de
  // qualquer janela ou o desaparecimento da inversão reinicia a sequência.
  if (tem3 && tem6 &&
      ((direcaoHisterese6h == 1 && direcaoHisterese3h == 2) ||
       (direcaoHisterese6h == 2 && direcaoHisterese3h == 1))) {
    if (confirmacoesInst < 3) confirmacoesInst++;
  } else {
    confirmacoesInst = 0;
  }

  // HOJE: prioridade a 3H; se não existir, usa 6H.
  // Se nenhuma estiver disponível, conserva a última previsão válida.
  int16_t tendenciaHoje = -32768;
  if (tem3) tendenciaHoje = tendencia3h;
  else if (tem6) tendenciaHoje = tendencia6h;

  if (tendenciaHoje != -32768) {
    byte direcao = tem3 ? direcaoHisterese3h : direcaoHisterese6h;
    zambrettiIndiceAtual = calcularZambrettiIndice(direcao, pressaoNivelMarAtual);
    direcaoZambretti = direcao;
    estadoHoje = classificarZambretti(direcao, pressaoNivelMarAtual);
    previsaoHojeValida = true;
  }

  // AMANHÃ: prioridade a 6H; se não existir, usa 3H.
  // Sem tendências válidas, mantém estadoAmanha e a sua validade anteriores.
  int16_t tendenciaAmanha = -32768;
  if (tem6) tendenciaAmanha = tendencia6h;
  else if (tem3) tendenciaAmanha = tendencia3h;

  if (tendenciaAmanha != -32768) {
    byte direcaoAmanha = tem6 ? direcaoHisterese6h : direcaoHisterese3h;
    estadoAmanha = classificarZambrettiEstado(direcaoAmanha, pressaoNivelMarAtual);
    previsaoAmanhaValida = true;
  }
}

const char* descricaoMeteo(byte condicao, int16_t t3, int16_t t6) {
  // V36.8.5 — descrições alinhadas com os critérios aprovados.
  // SOL: MELH (subida coerente), EST (3H e 6H estáveis), caso contrário BOM.
  // NUBL: INST apenas após inversão confirmada; caso contrário NUBL.
  // CHUV: MAU por deterioração recente; caso contrário CHUV.
  // LIMPO, VAR, MNUBL, MCHUV e TROV não são inferidos pela pressão local.

  if (condicao == 0) {
    if (t3 != -32768 && t6 != -32768 && t3 >= 30 && t6 >= 40)
      return "MELH";
    if (t3 != -32768 && t6 != -32768 &&
        direcaoHisterese3h == 0 && direcaoHisterese6h == 0)
      return "EST";
    return "BOM";
  }

  if (condicao == 1) {
    if (confirmacoesInst >= 3) return "INST";
    return "NUBL";
  }

  if (t3 != -32768 && t3 <= -16) return "MAU";
  return "CHUV";
}

// V36.8.5 — a descrição de AMANHÃ acompanha a prioridade temporal
// da sua classificação: 6H; usa 3H apenas quando 6H não está disponível.
// Não altera o estado classificado nem as direções de histerese.
const char* descricaoMeteoAmanha(byte condicao, int16_t t3, int16_t t6) {
  int16_t tendencia = (t6 != -32768) ? t6 : t3;
  byte direcao = (t6 != -32768) ? direcaoHisterese6h : direcaoHisterese3h;

  if (condicao == 0) {
    if (tendencia != -32768 &&
        ((t6 != -32768 && t6 >= 40) || (t6 == -32768 && t3 >= 30)))
      return "MELH";
    if (tendencia != -32768 && direcao == 0) return "EST";
    return "BOM";
  }
  if (condicao == 1) {
    if (confirmacoesInst >= 3) return "INST";
    return "NUBL";
  }
  if (tendencia != -32768 && tendencia <= -16) return "MAU";
  return "CHUV";
}

bool lerMeteorologia() {
  if (!bmeOK) {
    confirmacoesInst = 0;
    return false;
  }
  if (!bmeMedirForcado()) {
    bmeWrite(0xF4, 0x00);
    confirmacoesInst = 0;
    return false;
  }
  bool leituraValida = bmeReadValues();
  // Garantir explicitamente Sleep entre medições, mesmo se a leitura falhar.
  bmeWrite(0xF4, 0x00);
  if (!leituraValida) {
    confirmacoesInst = 0;
    return false;
  }

  // Guardamos pressão reduzida ao nível do mar, para que a tendência use
  // exatamente a mesma grandeza meteorológica que o Zambretti.
  pressaoNivelMarAtual = pressaoNivelMar10();
  historicoMeteo[indiceHistorico].pressao = pressaoNivelMarAtual;
  historicoMeteo[indiceHistorico].minuto = minutoMeteoAtual();
  indiceHistorico++;
  if (indiceHistorico >= METEO_HISTORICO) indiceHistorico = 0;
  if (numeroHistorico < METEO_HISTORICO) numeroHistorico++;

  atualizarPrevisoes();
  return true;
}

byte condicaoHoje() {
  return estadoHoje;
}

const unsigned char* iconeMeteo(byte condicao) {
  if (condicao == 2) return IconRainy;
  if (condicao == 1) return IconCloudy;
  return IconClear;
}
uint16_t lerBateria() {
  uint16_t soma = 0;
  for (byte i = 0; i < 16; i++) {
    soma += analogRead(BATTERY_PIN);
    delayMicroseconds(300);
  }
  uint32_t media = soma / 16UL;
  uint32_t mv = (media * 5056UL) / 1023UL;
  // Corrigir o desvio observado e impedir que a calibração apresente >4,20 V.
  mv = (mv * BATTERY_CAL_NUM + (BATTERY_CAL_DEN / 2UL)) / BATTERY_CAL_DEN;
  if (mv > BATTERY_MAX_MV) mv = BATTERY_MAX_MV;
  return (uint16_t)mv;
}
void backlightAtivar() {
  backlightLigado = true;
  backlightAte = millis() + BACKLIGHT_TIMEOUT;
  brilhoAtual = BRILHO_FIXO;
  analogWrite(LCD_LIGHT, 255 - BRILHO_FIXO);
}
void atualizarBacklight() {
  if (!backlightLigado) {
    digitalWrite(LCD_LIGHT, HIGH);
    return;
  }
  if ((long)(millis() - backlightAte) >= 0) {
    backlightLigado = false;
    digitalWrite(LCD_LIGHT, HIGH);
    return;
  }
  analogWrite(LCD_LIGHT, 255 - BRILHO_FIXO);
}
void desenharDespertador(int x, int y) {
  display.drawCircle(x + 5, y + 6, 4, BLACK);
  display.drawLine(x + 2, y + 2, x, y, BLACK);
  display.drawLine(x + 8, y + 2, x + 10, y, BLACK);
  display.drawLine(x + 5, y + 6, x + 5, y + 3, BLACK);
  display.drawLine(x + 5, y + 6, x + 7, y + 7, BLACK);
  display.drawLine(x + 2, y + 10, x + 1, y + 12, BLACK);
  display.drawLine(x + 8, y + 10, x + 9, y + 12, BLACK);
}
void desenharSino(int x, int y) {
  display.drawCircle(x + 6, y + 7, 4, BLACK);
  display.drawLine(x + 6, y + 7, x + 6, y + 4, BLACK);
  display.drawLine(x + 6, y + 7, x + 8, y + 8, BLACK);
  display.drawLine(x + 2, y + 2, x + 4, y + 1, BLACK);
  display.drawLine(x + 4, y + 1, x + 5, y + 3, BLACK);
  display.drawLine(x + 10, y + 2, x + 8, y + 1, BLACK);
  display.drawLine(x + 8, y + 1, x + 7, y + 3, BLACK);
  display.drawLine(x + 3, y + 11, x + 2, y + 13, BLACK);
  display.drawLine(x + 9, y + 11, x + 10, y + 13, BLACK);
}
void desenharBateria(uint16_t tensao) {
  const int x = 24;
  const int y = 38;
  display.drawRect(x, y, 25, 10, BLACK);
  display.fillRect(x + 25, y + 3, 2, 4, BLACK);
  byte nivel = 0;
  if (tensao >= 4000) nivel = 4;
  else if (tensao >= 3700) nivel = 3;
  else if (tensao >= 3500) nivel = 2;
  else if (tensao >= 3300) nivel = 1;
  for (byte i = 0; i < nivel; i++)
    display.fillRect(x + 3 + i * 5, y + 3, 4, 4, BLACK);
}
void desenharPrincipal() {
  display.clearDisplay();
  display.setTextColor(BLACK);
  DateTime agora = rtcOK ? rtc.now() : DateTime(2026, 1, 1, 0, 0, 0);
  display.setTextSize(2);
  // Centra a hora na largura livre do LCD, reservando espaço para o sino.
  const int xHora = alarmeLigado ? 5 : 12;
  display.setCursor(xHora, 0);
  if (agora.hour() < 10) display.print("0");
  display.print(agora.hour());
  display.setCursor(xHora + 24, 0);
  if ((millis() / 1000UL) % 2 == 0)
    display.print(":");
  else
    display.print(" ");
  display.setCursor(xHora + 36, 0);
  if (agora.minute() < 10) display.print("0");
  display.print(agora.minute());
  if (alarmeLigado)
    desenharSino(71, 1);
  display.setTextSize(1);
  display.setCursor(12, 17);
  if (agora.day() < 10) display.print("0");
  display.print(agora.day());
  display.print("/");
  if (agora.month() < 10) display.print("0");
  display.print(agora.month());
  display.print("/");
  display.print(agora.year());
  display.drawLine(0, 26, 83, 26, BLACK);
  display.setCursor(0, 29);
  display.print("TEMP:");
  if (bmeOK) {
    display.print(temperaturaAtual10 / 10);
    display.print('.');
    display.print(abs(temperaturaAtual10 % 10));
  } else {
    display.print("--.-");
  }
  display.print("C");
  if (previsaoHojeValida)
    display.drawBitmap(66, 30, iconeMeteo(condicaoHoje()), 16, 16, BLACK);
  display.setCursor(0, 40);
  display.print("BAT:");
  desenharBateria(batteryVoltage);
  display.display();
}
// Rotina comum para desenhar linhas de menus no LCD.
void desenharItensMenu(const char* const itens[], byte quantidade, byte yInicial) {
  for (byte i = 0; i < quantidade; i++) {
    byte y = yInicial + i * 8;
    display.setCursor(0, y);
    display.print(i == menuIndex ? '>' : ' ');
    display.setCursor(8, y);
    display.print(itens[i]);
  }
}

void desenharMenuPrincipal() {
  const char* itens[5] = {
    "PREVISAO",
    "RELOGIO",
    "ALARME",
    "SERVICE",
    "SAIR"
  };
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(BLACK);
  // Sem o titulo "MENU": aproveitamos toda a altura do Nokia 5110.
  desenharItensMenu(itens, 5, 0);
  display.display();
}
const char* imprimirDiaSemanaTexto(byte diaSemana) {
  static const char* dias[7] = {
    "DOM", "SEG", "TER", "QUA", "QUI", "SEX", "SAB"
  };
  return dias[diaSemana % 7];
}
void imprimirDiaSemana(byte diaSemana) {
  display.print(imprimirDiaSemanaTexto(diaSemana));
}
void centrarTexto(const char* texto, int centro, int y) {
  int largura = strlen(texto) * 6;
  display.setCursor(centro - (largura / 2), y);
  display.print(texto);
}

void desenharPrevisao() {
  // V33.3 — previsao em duas colunas: hoje + amanha.
  // O ecrã principal continua a mostrar a condicao de hoje.
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(BLACK);

  DateTime agora = rtcOK ? rtc.now() : DateTime(2026, 1, 1, 0, 0, 0);
  DateTime amanha = agora + TimeSpan(1, 0, 0, 0);

  byte cHoje = condicaoHoje();
  byte cAmanha = estadoAmanha;

  const char* descHoje = previsaoHojeValida ? descricaoMeteo(cHoje, tendencia3h, tendencia6h) : "N/D";
  // A descrição respeita a janela escolhida e o respetivo limite.
  const char* descAmanha = previsaoAmanhaValida
      ? descricaoMeteoAmanha(cAmanha, tendencia3h, tendencia6h)
      : "N/D";

  // Cabecalho
  centrarTexto("PREVISAO", 42, 0);
  display.drawLine(0, 9, 83, 9, BLACK);

  // Hoje / amanha
  centrarTexto(imprimirDiaSemanaTexto(agora.dayOfTheWeek()), 21, 12);
  centrarTexto(imprimirDiaSemanaTexto(amanha.dayOfTheWeek()), 63, 12);

  // Icones, um por coluna.
  if (previsaoHojeValida)
    display.drawBitmap(13, 21, iconeMeteo(cHoje), 16, 16, BLACK);
  if (previsaoAmanhaValida)
    display.drawBitmap(55, 21, iconeMeteo(cAmanha), 16, 16, BLACK);

  // Descricao compacta, centrada em cada coluna.
  centrarTexto(descHoje, 21, 40);
  centrarTexto(descAmanha, 63, 40);

  display.display();
}

void desenharMenuRelogio() {
  const char* itens[4] = {
    "HORA",
    "MIN",
    "DATA",
    "SALVAR"
  };

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(BLACK);
  display.setCursor(0, 0);
  display.print(F("RELOGIO"));
  display.drawLine(0, 9, 83, 9, BLACK);

  desenharItensMenu(itens, NUM_MENU_RELOGIO, 12);

  display.display();
}
void desenharMenuAlarme() {
  const char* itens[4] = {
    "ESTADO",
    "HORA",
    "MIN",
    "SALVAR"
  };
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(BLACK);

  // Sem titulo: quatro linhas limpas no Nokia 5110.
  desenharItensMenu(itens, NUM_MENU_ALARME, 0);

  display.setCursor(50, 0);
  display.print(alarmeLigado ? F("ON") : F("OFF"));
  display.setCursor(50, 8);
  if (alarmeHora < 10) display.print('0');
  display.print(alarmeHora);
  display.print(':');
  if (alarmeMinuto < 10) display.print('0');
  display.print(alarmeMinuto);

  display.display();
}

void desenharEditor(const char* titulo, const char* valor, const char* ajuda) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print(titulo);
  display.drawLine(0, 9, 83, 9, BLACK);
  display.setTextSize(2);
  display.setCursor(12, 15);
  display.print(valor);
  display.setTextSize(1);
  display.setCursor(0, 38);
  display.print(ajuda);
  display.display();
}
void desenharEditorData() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(BLACK);

  display.setCursor(8, 0);
  display.print(F("AJUSTAR DATA"));
  display.drawLine(0, 9, 83, 9, BLACK);

  display.setCursor(0, 14);
  display.print(campoData == 0 ? '>' : ' ');
  display.print(F("Dia    : "));
  if (ajusteDia < 10) display.print('0');
  display.print(ajusteDia);

  display.setCursor(0, 22);
  display.print(campoData == 1 ? '>' : ' ');
  display.print(F("Mes    : "));
  if (ajusteMes < 10) display.print('0');
  display.print(ajusteMes);

  display.setCursor(0, 30);
  display.print(campoData == 2 ? '>' : ' ');
  display.print(F("Ano    : "));
  display.print(ajusteAno % 100);

  display.setCursor(0, 40);
  display.print(campoData == 2 ? '>' : ' ');
  display.print(F("SALVAR"));

  display.display();
}
const char* textoDirecaoZambretti() {
  if (direcaoZambretti == 1) return "SUB";
  if (direcaoZambretti == 2) return "DESC";
  return "EST";
}

const char* textoEstadoMeteo(byte estado) {
  if (estado == 0) return "SOL";
  if (estado == 1) return "NUBL";
  return "CHUV";
}

void imprimirPressaoService(uint16_t p) {
  if (!p) { display.print(F("----.-")); return; }
  display.print(p / 10); display.print('.'); display.print(p % 10);
}

// Imprime uma tendência já calculada, sem repetir a sequência de formatação.
void imprimirValorTendenciaService(int16_t tendencia) {
  if (tendencia == -32768) { display.print(F("--.-")); return; }
  if (tendencia < 0) display.print('-');
  else display.print('+');
  int16_t valorAbsoluto = (tendencia < 0) ? -tendencia : tendencia;
  display.print(valorAbsoluto / 10); display.print('.');
  display.print(valorAbsoluto % 10);
}

void imprimirTendenciaService(const __FlashStringHelper* rotulo, int16_t tendencia, int y) {
  display.setCursor(0, y);
  display.print(rotulo);
  imprimirValorTendenciaService(tendencia);
}

void imprimirBaseService() {
  if (tendencia3h != -32768) {
    imprimirTendenciaService(F("BASE:"), tendencia3h, 32); display.print(F(" 3H"));
  } else if (tendencia6h != -32768) {
    imprimirTendenciaService(F("BASE:"), tendencia6h, 32); display.print(F(" 6H"));
  } else {
    imprimirTendenciaService(F("BASE:"), -32768, 32);
  }
}

void desenharService(byte pagina) {
  display.clearDisplay();
  display.setTextSize(1); display.setTextColor(BLACK);

  // Página 1/2: conteúdo original da página 1/3, sem alterações.
  if (pagina == 1) {
    display.setCursor(66, 40); display.print(F("1/2"));
    display.setCursor(0, 0); display.print(F("RAW: ")); imprimirPressaoService(pressaoAtual);
    display.setCursor(0, 8); display.print(F("SL : ")); imprimirPressaoService(pressaoNivelMarAtual);
    imprimirTendenciaService(F("3H : "), tendencia3h, 16);
    imprimirTendenciaService(F("6H : "), tendencia6h, 24);
    imprimirBaseService();
    display.display(); return;
  }

  // Página 2/2: DIR e Z + referências históricas 3H/6H + versão.
  // HOJE/AMANHÃ já estão na página de previsão; bateria no ecrã principal.
  display.setCursor(0, 0); display.print(F("DIR:"));
  display.print(textoDirecaoZambretti());
  display.print(F(" Z:")); display.print(zambrettiIndiceAtual);

  display.setCursor(0, 8); display.print(F("3H "));
  if (diagTem3) { display.print(diagIdade3); display.print('m'); }
  else display.print(F("--"));
  display.setCursor(0, 16);
  if (diagTem3) {
    imprimirPressaoService(diagPressao3); display.print(' ');
    imprimirValorTendenciaService(tendencia3h);
  } else display.print(F("------ --"));

  display.setCursor(0, 24); display.print(F("6H "));
  if (diagTem6) { display.print(diagIdade6); display.print('m'); }
  else display.print(F("--"));
  display.setCursor(0, 32);
  if (diagTem6) {
    imprimirPressaoService(diagPressao6); display.print(' ');
    imprimirValorTendenciaService(tendencia6h);
  } else display.print(F("------ --"));

  display.setCursor(0, 40); display.print(F("V36.8.5"));
  display.setCursor(66, 40); display.print(F("2/2"));
  display.display(); return;
}

void desenharTelaAtual() {
  char valor[17];
  switch (telaAtual) {
    case TELA_PRINCIPAL:
      desenharPrincipal();
      break;
    case TELA_MENU_PRINCIPAL:
      desenharMenuPrincipal();
      break;
    case TELA_PREVISAO:
      desenharPrevisao();
      break;
    case TELA_MENU_RELOGIO:
      desenharMenuRelogio();
      break;
    case TELA_EDIT_HORA:
      valor[0] = '0' + (ajusteHora / 10);
      valor[1] = '0' + (ajusteHora % 10);
      valor[2] = ':';
      valor[3] = '0' + (ajusteMinuto / 10);
      valor[4] = '0' + (ajusteMinuto % 10);
      valor[5] = '\0';
      desenharEditor("HORA", valor, "UP/DN AJ. M=OK");
      break;
    case TELA_EDIT_MIN:
      valor[0] = '0' + (ajusteMinuto / 10);
      valor[1] = '0' + (ajusteMinuto % 10);
      valor[2] = '\0';
      desenharEditor("MINUTO", valor, "UP/DN AJ. M=OK");
      break;
    case TELA_EDIT_DATA:
      desenharEditorData();
      break;
    case TELA_MENU_ALARME:
      desenharMenuAlarme();
      break;
    case TELA_EDIT_ALARME_ESTADO:
      desenharEditor("ESTADO", alarmeLigado ? "ON" : "OFF",
                     "UP/DN TROCAR  M=OK");
      break;
    case TELA_EDIT_ALARME_HORA:
      valor[0] = '0' + (alarmeHora / 10);
      valor[1] = '0' + (alarmeHora % 10);
      valor[2] = '\0';
      desenharEditor("HORA", valor, "UP/DN AJ. M=OK");
      break;
    case TELA_EDIT_ALARME_MIN:
      valor[0] = '0' + (alarmeMinuto / 10);
      valor[1] = '0' + (alarmeMinuto % 10);
      valor[2] = '\0';
      desenharEditor("MINUTO", valor, "UP/DN AJ. M=OK");
      break;
    case TELA_SERVICE_1:
      desenharService(1);
      break;
    case TELA_SERVICE_2:
      desenharService(2);
      break;
  }
}
void iniciarAcerto() {
  DateTime agora = rtc.now();
  ajusteHora = agora.hour();
  ajusteMinuto = agora.minute();
  ajusteDia = agora.day();
  ajusteMes = agora.month();
  ajusteAno = agora.year();
  campoData = 0;
  menuIndex = 0;
  telaAtual = TELA_MENU_RELOGIO;
}
int diasNoMes(int ano, int mes) {
  if (mes == 2) {
    bool bissexto =
      ((ano % 4 == 0 && ano % 100 != 0) ||
       (ano % 400 == 0));
    return bissexto ? 29 : 28;
  }
  if (mes == 4 || mes == 6 || mes == 9 || mes == 11)
    return 30;
  return 31;
}
void atualizarDiaLimite() {
  int maxDia = diasNoMes(ajusteAno, ajusteMes);
  if (ajusteDia > maxDia)
    ajusteDia = maxDia;
  if (ajusteDia < 1)
    ajusteDia = 1;
}
void guardarAcerto() {
  if (!rtcOK)
    return;
  int maxDia = diasNoMes(ajusteAno, ajusteMes);
  if (ajusteDia > maxDia)
    ajusteDia = maxDia;
  rtc.adjust(DateTime(
    ajusteAno,
    ajusteMes,
    ajusteDia,
    ajusteHora,
    ajusteMinuto,
    0
  ));
}
void iniciarEdicaoAlarme() {
  menuIndex = 0;
  telaAtual = TELA_MENU_ALARME;
}
bool botaoAlarmePremido() {
  return digitalRead(BTN_UP) == LOW || digitalRead(BTN_DOWN) == LOW || digitalRead(BTN_MENU) == LOW;
}
bool bipAlarme(byte ms) {
  tone(BUZZER_PIN, FREQUENCIA_ALARME);
  unsigned long t = millis();
  while (millis() - t < ms) {
    if (botaoAlarmePremido()) { noTone(BUZZER_PIN); return false; }
    delay(5);
  }
  noTone(BUZZER_PIN);
  return true;
}
bool pausaAlarme(byte ms) {
  unsigned long t = millis();
  while (millis() - t < ms) {
    if (botaoAlarmePremido()) return false;
    delay(5);
  }
  return true;
}
bool tocarAlarmePadrao() {
  for (byte grupo = 0; grupo < 2; grupo++) {
    for (byte i = 0; i < 3; i++) {
      if (!bipAlarme(150)) return false;
      if (i < 2 && !pausaAlarme(100)) return false;
    }
    if (!pausaAlarme(500)) return false;
  }
  for (byte i = 0; i < 3; i++) {
    if (!bipAlarme(100)) return false;
    if (i < 2 && !pausaAlarme(70)) return false;
  }
  return pausaAlarme(900);
}
void verificarAlarme() {
  if (!rtcOK || !alarmeLigado) return;
  DateTime agora = rtc.now();
  uint16_t diaAtual = (uint16_t)(agora.unixtime() / 86400UL);
  if (diaAlarmeExecutado != diaAtual) {
    alarmeDisparadoHoje = false;
    diaAlarmeExecutado = diaAtual;
  }
  if (agora.hour() == alarmeHora && agora.minute() == alarmeMinuto && !alarmeDisparadoHoje) {
    alarmeDisparadoHoje = true;
    backlightAtivar();
    while (!botaoAlarmePremido()) {
      backlightAtivar();
      if (!tocarAlarmePadrao()) break;
    }
    noTone(BUZZER_PIN);

    // Qualquer botão que silencie o alarme devolve o relógio ao ecrã principal.
    telaAtual = TELA_PRINCIPAL;
    rotacaoAutomatica = true;
    ultimaRotacao = millis();
    estadoAnteriorUP = digitalRead(BTN_UP);
    estadoAnteriorDOWN = digitalRead(BTN_DOWN);
    estadoAnteriorMENU = digitalRead(BTN_MENU);
    backlightAtivar();
    desenharTelaAtual();
  }
}
void bipBotao() {
  tone(BUZZER_PIN, 1900);
  delay(28);
  noTone(BUZZER_PIN);
}
void botaoDirecao(bool subir) {
  backlightAtivar();
  switch (telaAtual) {
    case TELA_PRINCIPAL:
    case TELA_PREVISAO:
      return;
    case TELA_MENU_PRINCIPAL:
    case TELA_MENU_RELOGIO:
    case TELA_MENU_ALARME: {
      byte quantidade = telaAtual == TELA_MENU_PRINCIPAL
          ? NUM_MENU_PRINCIPAL
          : (telaAtual == TELA_MENU_RELOGIO ? NUM_MENU_RELOGIO : NUM_MENU_ALARME);
      if (subir) {
        if (menuIndex == 0) menuIndex = quantidade - 1;
        else menuIndex--;
      } else {
        menuIndex++;
        if (menuIndex >= quantidade) menuIndex = 0;
      }
      return;
    }
    case TELA_EDIT_HORA:
      if (subir) {
        ajusteHora++;
        if (ajusteHora > 23) ajusteHora = 0;
      } else if (ajusteHora == 0) ajusteHora = 23;
      else ajusteHora--;
      return;
    case TELA_EDIT_MIN:
      if (subir) {
        ajusteMinuto++;
        if (ajusteMinuto > 59) ajusteMinuto = 0;
      } else if (ajusteMinuto == 0) ajusteMinuto = 59;
      else ajusteMinuto--;
      return;
    case TELA_EDIT_DATA:
      if (campoData == 0) {
        if (subir) {
          ajusteDia++;
          if (ajusteDia > diasNoMes(ajusteAno, ajusteMes)) ajusteDia = 1;
        } else if (ajusteDia <= 1) ajusteDia = diasNoMes(ajusteAno, ajusteMes);
        else ajusteDia--;
      }
      else if (campoData == 1) {
        if (subir) {
          ajusteMes++;
          if (ajusteMes > 12) ajusteMes = 1;
        } else if (ajusteMes <= 1) ajusteMes = 12;
        else ajusteMes--;
        atualizarDiaLimite();
      }
      else {
        if (subir) {
          ajusteAno++;
          if (ajusteAno > 2099) ajusteAno = 2000;
        } else if (ajusteAno <= 2000) ajusteAno = 2099;
        else ajusteAno--;
        atualizarDiaLimite();
      }
      return;
    case TELA_SERVICE_1:
    case TELA_SERVICE_2:
      telaAtual = (telaAtual == TELA_SERVICE_1) ? TELA_SERVICE_2 : TELA_SERVICE_1;
      return;
    case TELA_EDIT_ALARME_ESTADO:
      alarmeLigado = !alarmeLigado;
      return;
    case TELA_EDIT_ALARME_HORA:
      if (subir) {
        alarmeHora++;
        if (alarmeHora > 23) alarmeHora = 0;
      } else if (alarmeHora == 0) alarmeHora = 23;
      else alarmeHora--;
      return;
    case TELA_EDIT_ALARME_MIN:
      if (subir) {
        alarmeMinuto++;
        if (alarmeMinuto > 59) alarmeMinuto = 0;
      } else if (alarmeMinuto == 0) alarmeMinuto = 59;
      else alarmeMinuto--;
      return;
  }
}
void botaoUP() { botaoDirecao(true); }
void botaoDOWN() { botaoDirecao(false); }
void botaoMENU() {
  backlightAtivar();
  switch (telaAtual) {
    case TELA_PRINCIPAL:
      rotacaoAutomatica = false;
      menuIndex = 0;
      telaAtual = TELA_MENU_PRINCIPAL;
      return;
    case TELA_MENU_PRINCIPAL:
      if (menuIndex == 0) {
        telaAtual = TELA_PREVISAO;
      }
      else if (menuIndex == 1) {
        iniciarAcerto();
      }
      else if (menuIndex == 2) {
        iniciarEdicaoAlarme();
      }
      else if (menuIndex == 3) {
        telaAtual = TELA_SERVICE_1;
      }
      else {
        telaAtual = TELA_PRINCIPAL;
        menuIndex = 0;
        ultimaRotacao = millis();
        rotacaoAutomatica = true;
      }
      return;
    case TELA_PREVISAO:
      telaAtual = TELA_MENU_PRINCIPAL;
      menuIndex = 0;
      rotacaoAutomatica = false;
      return;
    case TELA_SERVICE_1:
    case TELA_SERVICE_2:
      telaAtual = TELA_MENU_PRINCIPAL;
      menuIndex = 3;
      rotacaoAutomatica = false;
      return;
    case TELA_MENU_RELOGIO:
      if (menuIndex == 0) {
        telaAtual = TELA_EDIT_HORA;
      }
      else if (menuIndex == 1) {
        telaAtual = TELA_EDIT_MIN;
      }
      else if (menuIndex == 2) {
        telaAtual = TELA_EDIT_DATA;
      }
      else {
        guardarAcerto();
        telaAtual = TELA_PRINCIPAL;
        rotacaoAutomatica = true;
      }
      return;
    case TELA_EDIT_HORA:
      telaAtual = TELA_EDIT_MIN;
      return;
    case TELA_EDIT_MIN:
      telaAtual = TELA_EDIT_DATA;
      campoData = 0;
      return;
    case TELA_EDIT_DATA:
      if (campoData < 2) {
        campoData++;
        atualizarDiaLimite();
      }
      else {
        guardarAcerto();
        telaAtual = TELA_PRINCIPAL;
        rotacaoAutomatica = true;
      }
      return;
    case TELA_MENU_ALARME:
      if (menuIndex == 0) {
        telaAtual = TELA_EDIT_ALARME_ESTADO;
      }
      else if (menuIndex == 1) {
        telaAtual = TELA_EDIT_ALARME_HORA;
      }
      else if (menuIndex == 2) {
        telaAtual = TELA_EDIT_ALARME_MIN;
      }
      else {
        guardarAlarmeEEPROM();
        telaAtual = TELA_MENU_PRINCIPAL;
        menuIndex = 2;
      }
      return;
    case TELA_EDIT_ALARME_ESTADO:
      guardarAlarmeEEPROM();
      telaAtual = TELA_MENU_ALARME;
      menuIndex = 0;
      return;
    case TELA_EDIT_ALARME_HORA:
      guardarAlarmeEEPROM();
      telaAtual = TELA_MENU_ALARME;
      menuIndex = 1;
      return;
    case TELA_EDIT_ALARME_MIN:
      guardarAlarmeEEPROM();
      telaAtual = TELA_MENU_ALARME;
      menuIndex = 2;
      return;
  }
}
void processarBotoes() {
  bool up = digitalRead(BTN_UP);
  bool down = digitalRead(BTN_DOWN);
  bool menu = digitalRead(BTN_MENU);

  // Se a iluminação estiver apagada, o primeiro toque serve apenas para
  // acordar/iluminar o painel. Esse toque não executa nenhuma função.
  // Assim, um toque em MENU não abre o menu e UP/DOWN não ficam a
  // interferir com a rotação automática. O segundo toque funciona normalmente.
  if (!backlightLigado &&
      ((estadoAnteriorUP == HIGH && up == LOW) ||
       (estadoAnteriorDOWN == HIGH && down == LOW) ||
       (estadoAnteriorMENU == HIGH && menu == LOW))) {
    backlightAtivar();
    menuPremido = false;
    estadoAnteriorUP = up;
    estadoAnteriorDOWN = down;
    estadoAnteriorMENU = menu;
    delay(5);
    return;
  }

  if (estadoAnteriorUP == HIGH && up == LOW) {
    rotacaoAutomatica = false;
    bipBotao();
    botaoUP();
    telaPrecisaAtualizar = true;
  }
  if (estadoAnteriorDOWN == HIGH && down == LOW) {
    rotacaoAutomatica = false;
    bipBotao();
    botaoDOWN();
    telaPrecisaAtualizar = true;
  }
  if (estadoAnteriorMENU == HIGH && menu == LOW) {
    rotacaoAutomatica = false;
    menuPremido = true;
    inicioPressaoMenu = millis();
  }
  if (estadoAnteriorMENU == LOW && menu == HIGH && menuPremido) {
    unsigned long duracao = millis() - inicioPressaoMenu;
    menuPremido = false;
    if (duracao >= 1000UL) {
      noTone(BUZZER_PIN);
      bipBotao();
      telaAtual = TELA_PRINCIPAL;
      menuIndex = 0;
      ultimaRotacao = millis();
      rotacaoAutomatica = true;
      telaPrecisaAtualizar = true;
    }
    else {
      bipBotao();
      botaoMENU();
      telaPrecisaAtualizar = true;
    }
  }
  estadoAnteriorUP = up;
  estadoAnteriorDOWN = down;
  estadoAnteriorMENU = menu;
  delay(5);
}
void atualizarRotacao() {
  if (!rotacaoAutomatica)
    return;
  if (telaAtual != TELA_PRINCIPAL && telaAtual != TELA_PREVISAO)
    return;
  if (millis() - ultimaRotacao < INTERVALO_ROTACAO)
    return;
  ultimaRotacao = millis();
  if (telaAtual == TELA_PRINCIPAL) {
    telaAtual = TELA_PREVISAO;
  }
  else {
    telaAtual = TELA_PRINCIPAL;
  }

  telaPrecisaAtualizar = true;
}
bool eNoite() {
  if (!rtcOK) return false;
  DateTime agora = rtc.now();
  return (agora.hour() < 6);
}

ISR(PCINT2_vect) {
  // D7 é a entrada INT/SQW do DS3231; D2/D3/D4 são os botões.
  // O mesmo vetor PCINT2 é usado pelos quatro sinais, por isso é
  // necessário identificar a origem antes de voltar do Power-Down.
  if ((PIND & _BV(PD7)) == 0) wakePorRTC = true;
  if ((PIND & (_BV(PD2) | _BV(PD3) | _BV(PD4))) != (_BV(PD2) | _BV(PD3) | _BV(PD4)))
    wakePorBotao = true;
}

void configurarWakePCINT() {
  // D7 = PCINT23, D2 = PCINT18, D3 = PCINT19, D4 = PCINT20.
  // Limpa qualquer pedido pendente antes de habilitar o grupo.
  PCICR &= ~_BV(PCIE2);
  PCMSK2 |= _BV(PCINT23) | _BV(PCINT18) | _BV(PCINT19) | _BV(PCINT20);
  PCIFR |= _BV(PCIF2);
  PCICR |= _BV(PCIE2);
}

void prepararWakeRTC() {
  DateTime agora = rtc.now();
  DateTime proximoEvento;

  // O sono começa à meia-noite e termina às 06:00.
  // A amostra final da noite fica em SRAM durante o Power-Down.
  // Como esta função só é chamada entre 00:00 e 05:59, o próximo
  // despertar normal é às 06:00 do mesmo dia.
  proximoEvento = DateTime(agora.year(), agora.month(), agora.day(), 6, 0, 0);

  // O alarme do utilizador mantém prioridade se ocorrer antes do despertar das 06:00.
  DateTime proximoAlarme = DateTime(agora.year(), agora.month(), agora.day(),
                                    alarmeHora, alarmeMinuto, 0);
  if (proximoAlarme <= agora)
    proximoAlarme = proximoAlarme + TimeSpan(1, 0, 0, 0);

  if (alarmeLigado && proximoAlarme < proximoEvento)
    proximoEvento = proximoAlarme;

  rtc.clearAlarm(1);
  rtc.disableAlarm(2);
  rtc.writeSqwPinMode(DS3231_OFF);
  rtc.setAlarm1(proximoEvento, DS3231_A1_Date);
}

void aplicarMudancaAutomaticaHora();

void dormirNoite() {
  if (!rtcOK || !eNoite()) return;

  // Não transportar uma confirmação de INST através do sono nocturno.
  confirmacoesInst = 0;

  display.clearDisplay();
  display.display();

  backlightLigado = false;
  digitalWrite(LCD_LIGHT, HIGH);

  if (bmeOK) {
    // Se já houve uma amostra neste minuto, não repetimos a medição
    // imediatamente antes de voltar a dormir.
    bool amostraNesteMinuto = false;
    if (numeroHistorico > 0) {
      uint8_t ultimoIndice = (indiceHistorico == 0)
          ? (METEO_HISTORICO - 1)
          : (indiceHistorico - 1);
      amostraNesteMinuto =
          historicoMeteo[ultimoIndice].minuto == minutoMeteoAtual();
    }
    if (!amostraNesteMinuto) {
      // Última amostra antes do sono: fixa a referência nocturna.
      if (lerMeteorologia()) ultimaLeituraMeteo = millis();
    }
    bmeWrite(0xF4, 0x00);
  }

  prepararWakeRTC();

  pinMode(RTC_SQW_PIN, INPUT_PULLUP);
  configurarWakePCINT();

  estadoAnteriorUP = digitalRead(BTN_UP);
  estadoAnteriorDOWN = digitalRead(BTN_DOWN);
  estadoAnteriorMENU = digitalRead(BTN_MENU);
  wakePorBotao = false;
  wakePorRTC = false;

  set_sleep_mode(SLEEP_MODE_PWR_DOWN);

  noInterrupts();
  configurarWakePCINT();
  sleep_enable();
  sleep_bod_disable();
  interrupts();

  sleep_cpu();

  sleep_disable();

  pinMode(BTN_UP, INPUT_PULLUP);
  pinMode(BTN_DOWN, INPUT_PULLUP);
  pinMode(BTN_MENU, INPUT_PULLUP);

  bool acordouPorRTC = wakePorRTC;

  if (rtcOK) rtc.clearAlarm(1);

  // Corrige primeiro o relógio ao despertar no domingo da mudança horária,
  // para que a verificação do alarme use já a hora local correta.
  aplicarMudancaAutomaticaHora();
  if (acordouPorRTC) {
    verificarAlarme();
  }

  // Medição ao acordar às 06:00: usa a referência próxima da meia-noite
  // que permanece no histórico em SRAM durante o Power-Down.
  if (bmeOK) {
    // Inicia o intervalo completo após a leitura válida do despertar.
    if (lerMeteorologia()) ultimaLeituraMeteo = millis();
  }

  telaAtual = TELA_PRINCIPAL;
  rotacaoAutomatica = true;
  ultimaRotacao = millis();

  estadoAnteriorUP = digitalRead(BTN_UP);
  estadoAnteriorDOWN = digitalRead(BTN_DOWN);
  estadoAnteriorMENU = digitalRead(BTN_MENU);

  if (wakePorBotao) backlightAtivar();

  desenharTelaAtual();
  wakePorBotao = false;
  wakePorRTC = false;
}

unsigned long ultimoSegundoLCD = 0;

// Mudança automática da hora em Portugal continental: último domingo de março
// (+1 h) e último domingo de outubro (-1 h). O registo EEPROM impede repetição,
// inclusive depois de reinícios. A aplicação a partir das 02:00 RTC também cobre
// o despertar às 06:00 após o deep sleep da meia-noite.
const byte DST_EEPROM_MAGIC = 0xD7;
const int DST_EEPROM_MAGIC_ADDR = 10;
const int DST_EEPROM_YEAR_ADDR = 8;
const int DST_EEPROM_MONTH_ADDR = 9;

void aplicarMudancaAutomaticaHora() {
  if (!rtcOK) return;
  DateTime agora = rtc.now();
  byte mes = agora.month();
  if (mes != 3 && mes != 10) return;
  if (agora.hour() < 2) return;

  byte ultimoDia = (byte)diasNoMes(agora.year(), mes);
  DateTime fimMes(agora.year(), mes, ultimoDia, 12, 0, 0);
  byte ultimoDomingo = (byte)(ultimoDia - fimMes.dayOfTheWeek());
  if (agora.day() != ultimoDomingo) return;

  if (EEPROM.read(DST_EEPROM_MAGIC_ADDR) == DST_EEPROM_MAGIC &&
      EEPROM.read(DST_EEPROM_YEAR_ADDR) == (byte)(agora.year() % 100) &&
      EEPROM.read(DST_EEPROM_MONTH_ADDR) == mes) return;

  DateTime corrigida = (mes == 3) ? agora + TimeSpan(3600) : agora - TimeSpan(3600);
  rtc.adjust(corrigida);
  EEPROM.update(DST_EEPROM_YEAR_ADDR, (byte)(agora.year() % 100));
  EEPROM.update(DST_EEPROM_MONTH_ADDR, mes);
  EEPROM.update(DST_EEPROM_MAGIC_ADDR, DST_EEPROM_MAGIC);
}

void setup() {
  pinMode(LCD_LIGHT, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(BTN_UP, INPUT_PULLUP);
  pinMode(BTN_DOWN, INPUT_PULLUP);
  pinMode(BTN_MENU, INPUT_PULLUP);
  pinMode(RTC_SQW_PIN, INPUT_PULLUP);
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(LCD_LIGHT, HIGH);
  Wire.begin();
  display.begin();
  display.setContrast(65);
  display.setRotation(0);
  display.setTextColor(BLACK);
  display.setTextSize(1);
  display.clearDisplay();
  display.display();
  rtcOK = rtc.begin();
  if (rtcOK && rtc.lostPower()) {
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }
  if (rtcOK) {
    rtc.writeSqwPinMode(DS3231_OFF);
    rtc.clearAlarm(1);
    aplicarMudancaAutomaticaHora();
  }
  bmeOK = bmeInit(0x76);
  if (!bmeOK)
    bmeOK = bmeInit(0x77);
  if (bmeOK && lerMeteorologia()) ultimaLeituraMeteo = millis();
  carregarAlarmeEEPROM();
  tone(BUZZER_PIN, 2000);
  delay(150);
  noTone(BUZZER_PIN);
  batteryVoltage = lerBateria();
  ultimaLeituraBateria = millis();
  brilhoAtual = BRILHO_FIXO;
  estadoAnteriorUP = digitalRead(BTN_UP);
  estadoAnteriorDOWN = digitalRead(BTN_DOWN);
  estadoAnteriorMENU = digitalRead(BTN_MENU);
  telaAtual = TELA_PRINCIPAL;
  ultimaRotacao = millis();
  rotacaoAutomatica = true;
  desenharTelaAtual();
}
void loop() {
  aplicarMudancaAutomaticaHora();
  // Entre as 00:00 e as 06:00, o ATmega entra em Power-Down.
  if (eNoite() && !backlightLigado) {
    dormirNoite();
    return;
  }

  processarBotoes();
  atualizarBacklight();
  verificarAlarme();
  atualizarRotacao();

  if (millis() - ultimaLeituraMeteo >= INTERVALO_METEO) {
    bool leituraValida = lerMeteorologia();
    // Mantém a cadência também após falha, evitando tentativas em cada loop;
    // uma leitura válida é marcada imediatamente após atualizar o histórico.
    ultimaLeituraMeteo = millis();
    if (leituraValida) telaPrecisaAtualizar = true;
  }

  if (millis() - ultimaLeituraBateria >= INTERVALO_BATERIA) {
    ultimaLeituraBateria = millis();
    batteryVoltage = lerBateria();
    telaPrecisaAtualizar = true;
  }

  // No ecrã principal, mantém-se o redesenho completo uma vez por segundo.
  if (telaAtual == TELA_PRINCIPAL) {
    unsigned long segundoAtual = millis() / 1000UL;
    if (segundoAtual != ultimoSegundoLCD) {
      ultimoSegundoLCD = segundoAtual;
      telaPrecisaAtualizar = true;
    }
  }

  if (telaPrecisaAtualizar) {
    telaPrecisaAtualizar = false;
    desenharTelaAtual();
  }

  delay(10);
}
