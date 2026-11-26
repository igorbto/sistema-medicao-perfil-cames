// ============================================================
// IGOR - SKETCH UNIFICADO
// ENCODER + RELÓGIO COMPARADOR
// ============================================================

#include <stdarg.h>
#include <math.h>

// ============================================================
// VARIÁVEIS DO ENCODER
// ============================================================

volatile long contador = 0;

// Interrupção - Canal A
void canalA() {
  if (digitalRead(3) == HIGH) {
    contador++;
  } else {
    contador--;
  }
}

// Interrupção - Canal B
void canalB() {
  if (digitalRead(2) == LOW) {
    contador++;
  } else {
    contador--;
  }
}


// ============================================================
// VARIÁVEIS DO RELÓGIO COMPARADOR
// ============================================================

#define TIMEOUT 90
#define MUXWAIT 16

// Guarda a última medida válida do relógio
volatile int medidaRelogio = 0;

// Indica se já existe uma medida válida
bool medidaValida = false;


// ============================================================
// FUNÇÃO DE AQUISIÇÃO DO RELÓGIO COMPARADOR
// ============================================================

bool lerRelogio(int &resultado) {

  unsigned long looptime;
  int shift;
  int val;
  int oldval;
  int inches;
  int negative;
  int outputval;

  looptime = millis();

  outputval = 0;
  inches = 0;
  negative = 0;
  shift = 0;

  while (1) {

    // ========================================================
    // MUX 0
    // ========================================================

    ADMUX = 0;

    __builtin_avr_delay_cycles(MUXWAIT);

    val = (ACSR & (1 << ACO));

    while (1) {

      oldval = val;

      val = (ACSR & (1 << ACO));

      if (!val && oldval)
        break;

      if ((millis() - looptime) > TIMEOUT)
        return false;
    }

    if ((millis() - looptime) > TIMEOUT)
      return false;


    // ========================================================
    // MUX 1
    // ========================================================

    ADMUX = 1;

    __builtin_avr_delay_cycles(MUXWAIT);

    val = (ACSR & (1 << ACO));

    if (!val) {

      if (shift < 12)
        outputval |= (1 << shift);

      if (shift == 23)
        inches = true;

      if (shift == 20)
        negative = true;
    }

    shift++;

    if (shift >= 24)
      break;
  }


  // ========================================================
  // CONVERSÃO DO VALOR
  // ========================================================

  if (!inches) {

    if (negative)
      outputval = -outputval;

    resultado = outputval;

    return true;
  }

  // Caso polegada não seja utilizada
  return false;
}


// ============================================================
// SETUP
// ============================================================

void setup() {

  Serial.begin(115200);


  // ----------------------------------------------------------
  // CONFIGURAÇÃO DO ENCODER
  // ----------------------------------------------------------

  pinMode(2, INPUT);
  pinMode(3, INPUT);

  attachInterrupt(
    digitalPinToInterrupt(2),
    canalA,
    RISING
  );

  attachInterrupt(
    digitalPinToInterrupt(3),
    canalB,
    RISING
  );


  // ----------------------------------------------------------
  // CONFIGURAÇÃO DO RELÓGIO COMPARADOR
  // ----------------------------------------------------------

  ADCSRA = 0;

  // ADC Control and Status Register B
  ADCSRB = (1 << ACME);

  // ADC Multiplexer Selection Register
  ADMUX = 0;

  // Analog Comparator Bandgap Select
  ACSR = (1 << ACBG);


//  Serial.println("Leitura angular + relogio iniciada."); #############################################################################################
}


// ============================================================
// LOOP PRINCIPAL
// ============================================================

void loop() {

  // ----------------------------------------------------------
  // 1. ATUALIZA A MEDIÇÃO DO RELÓGIO
  // ----------------------------------------------------------

  int novaMedida;

  if (lerRelogio(novaMedida)) {

    medidaRelogio = novaMedida;
    medidaValida = true;
  }


  // ----------------------------------------------------------
  // 2. OBTÉM A CONTAGEM ATUAL DO ENCODER
  // ----------------------------------------------------------

  long contagem;

  noInterrupts();
  contagem = contador;
  interrupts();


  // ----------------------------------------------------------
  // CONFIGURAÇÃO DA FAIXA ANGULAR
  // ----------------------------------------------------------

  int FaixaMedicao = 360;  //                             ATUALIZA ELA SE QUISER FAZER LOOP NAS VOLTAS AQUI NO CODIGO (DE 360 OU 720)


  // ----------------------------------------------------------
  // GUARDA A ÚLTIMA CONTAGEM ENVIADA
  // ----------------------------------------------------------

  static long ultimaContagem = 0;


  // ----------------------------------------------------------
  // 3. SÓ IMPRIME QUANDO O ENCODER MUDAR
  // ----------------------------------------------------------

  if (contagem != ultimaContagem) {

    // --------------------------------------------------------
    // CALCULA O ÂNGULO
    // --------------------------------------------------------

    float angulo = contagem * 360.0 / 2048.0;


    // --------------------------------------------------------
    // MANTÉM O ÂNGULO DENTRO DA FAIXA
    // --------------------------------------------------------

    //angulo = fmod(angulo, FaixaMedicao);                         //eu fiz isso pra contar até os 360 ou 720, conforme a variavel FaixadeMedicao

    if (angulo < 0) {
      angulo += FaixaMedicao;
    }


    // --------------------------------------------------------
    // IMPRIME CONTAGEM + ÂNGULO + MEDIDA
    // --------------------------------------------------------

   // Serial.print("Pulso "); #############################################################################################
    //Serial.print(contagem); #############################################################################################

    //Serial.print(" | Angulo "); #############################################################################################
    Serial.print(angulo, 3);

    Serial.print(";");

   // Serial.print(" | Medida "); #############################################################################################

    if (medidaValida) {

      int valor = medidaRelogio;

      int parteInteira = valor / 100;
      int parteDecimal = valor % 100;

      if (parteDecimal < 0)
        parteDecimal = -parteDecimal;

      Serial.print(parteInteira);
      Serial.print(".");

      if (parteDecimal < 10)
        Serial.print("0");

      Serial.print(parteDecimal);

    } else {

      Serial.print("0"); // provavelmente relogio esta desligado - conferir display do relogio
    }

    Serial.println();


    // --------------------------------------------------------
    // ATUALIZA A ÚLTIMA CONTAGEM
    // --------------------------------------------------------

    ultimaContagem = contagem;
  }
}