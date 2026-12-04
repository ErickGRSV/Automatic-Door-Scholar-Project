 //importando a biblioteca do sensor biométrico
#include <Adafruit_Fingerprint.h>
#include <SoftwareSerial.h>

//importando a biblioteca do teclado de membrana
#include <Keypad.h>

//importando a biblioteca dos servos
#include <Servo.h>

// Pinos do SoftwareSerial: RX (pino 0) e TX (pino 1)
SoftwareSerial mySerial(50, 52);

// Instanciando o sensor que está ligado à porta serial
Adafruit_Fingerprint finger = Adafruit_Fingerprint(&mySerial);

//variável para a senha
const String senha = "54321";
String senhaDigitada = "";

//variável de tentativas de acesso
int tentativas = 5;

//Objeto do servo para manipulá-lo.
Servo servo1;
bool portaAutorizada = false;

//Variável dos pinos dos leds
int ledRed = 4;
int ledYellow = 6;
int ledGreen = 5;

//Variável do pino do buzzer
int buzzer = 7;

//Variável do servomotor
int servo = 10;

//Variável dos pinos do sensor ultrassônico
// const int trig = 11;
// const int echo = 10;

//variável da quantidade das colunas do teclado de membrana
const byte LINHAS = 4;
const byte COLUNAS = 4;

//variável que possui o valor de cada tecla
char teclas[LINHAS][COLUNAS] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};

//pinos de cada linha do teclado
byte pinosLinhas[LINHAS] = {34, 36, 38, 40};

//pinos de cada coluna do teclado
byte pinosColunas[COLUNAS] = {42, 44, 46, 48};

//Mapeando cada tecla do teclado
Keypad keypad = Keypad(
  makeKeymap(teclas), pinosLinhas, pinosColunas, LINHAS, COLUNAS);


//------------------------------------------------------------------


//Funções para facilitar a leitura do loop()
//------------------------------------------------------------------

 void verificarSenha() {

//Condicional para verificar a senha digitada 

  /*Se a senha digitada for igual a senha cadastrada,
  o led verde acenderá, o servo motor 'abrirá', e, 
  para confirmar que o sistema está funcionando, o 
  buzzer emitirá um som agradável e, exibimos uma
  mensagem de sucesso no monitor serial. Esperam-se
  5 segundos para depois, fechar e desligar
  o led, buzzer e fechar o servo motor.*/
  
//Variável de tentativas de digitação de senha

  if (senhaDigitada == senha) {
    portaAutorizada = true;
    
    sucesso();

    servo1.write(180);
    Serial.println("Senha correta!\nAbrindo porta...");

    delay(5000);
    
    servo1.write(90);
    portaAutorizada = false;

    /*Aqui reiniciamos a senha e mantemos a quantidade
    de tentativas de acesso.*/
    tentativas = 5;
    senhaDigitada = "";

  } 
  
  else {//o else será ativado caso a senha digitada esteja incorreta
    
    //a cada tentativa e nenhum sucesso, as tentativas diminuem gradativamente
    tentativas--;
    
    /*Quando a senha digitada for incorreta, o led vermelho
    acenderá, o servo mantém-se fechado, no serial, exibi-se
    uma mensagem de erro e de tentativa, o buzzer emite um
    som mais grave, mostra-se as tentativas restantes e a 
    senha digitada pelo usuário é apagada automaticamente.
    Espera-se 500 milissegundos para desligar tudo.
    
    Digitando a senha correta antes de exceder as tentativas,
    a porta será liberada.*/

    digitalWrite(ledRed, HIGH);
    servo1.write(90);
    Serial.println("Senha incorreta!\nTente novamente");
    
    erro();

    Serial.println("Tentativas restantes: ");
    Serial.println(tentativas);

    //limpa a senha a cada nova tentativa
    senhaDigitada = "";

    delay(500);
    } 

    /*Caso o número de tentativas seja excedido, o acesso ao
    usuário será bloqueado e o sistema fará a solicitação de
    um técnico ou responsável que possa ajudar a pessoa.*/

    if (tentativas == 0) {

    Serial.println("Limite de tentativas excedidos\nAcesso bloqueado");
    Serial.println("Solicite um técnico ou responsável");
    
    acionarResponsavel();

    //Aguarda o técnico e ou/responsável antes de liberar novamente.
    delay(800);

    //reseta as tentativas após o bloqueio
    tentativas = 5;

    }

  }
  

//--------------------------------------------------------------------

//Função para verificar se a porta está aberta ou fechada

  void verificarPorta(){

    if (servo1.read() == 180 && portaAutorizada == false) {

    Serial.println("A porta está aberta, feche imediatamente");
    
    acionarResponsavel();

    }

    else if (servo1.read() == 90) {
      digitalWrite(ledYellow, LOW);
      noTone(buzzer);
    }

  }

//------------------------------------------------------------------

/*Função para realizar a montagem e localização do ID e retornar
  o ID encontrado ou retornar -1*/


uint8_t localizarIDez() {
  // 1. Captura a imagem do dedo
  uint8_t p = finger.getImage();
  if (p != FINGERPRINT_OK) return -1;

  // 2. Converte a imagem em template (características)
  p = finger.image2Tz();
  if (p != FINGERPRINT_OK) return -1;

  // 3. Busca rápida no banco de dados do sensor
  p = finger.fingerFastSearch();
  if (p != FINGERPRINT_OK) return -1;

  // 4. Retorna o ID do dedo correspondente
  return finger.fingerID;
}


//------------------------------------------------------------------  

// Função para cadastrar uma nova digital, onde requer duas leituras do mesmo dedo

void cadastrarDigital() {

uint8_t enroll(uint8_t id) {
  uint8_t p = -1;
  Serial.println("Digite o dedo no sensor...");

  // ── Primeira leitura ──
  while (p != FINGERPRINT_OK) {

    p = finger.getImage();

    if (p == FINGERPRINT_OK) {
    
      sucesso();

      Serial.println("Imagem capturada");

    else if (p == FINGERPRINT_NOFINGER)
      ;  // Sem dedo, continua tentando

    else {

      erro();

      Serial.println("Erro ao capturar imagem");
      return p;

    }
  }

  // Converte a 1ª imagem em template (slot 1)
  p = finger.image2Tz(1);
  if (p != FINGERPRINT_OK) {
    
    erro();

    Serial.println("Erro ao converter imagem 1");
    return p;

  }

  Serial.println("Remova o dedo...");
  delay(2000);  // Pausa para o usuário retirar o dedo

  // Aguarda até que o dedo seja removido
  while (p != FINGERPRINT_NOFINGER) {
    p = finger.getImage();
  }

  // ── Segunda leitura ──
  digitalWrite(ledYellow,HIGH);
  Serial.println("Encoste o dedo novamente...");
  delay(300);
  digitalWrite(ledYellow,LOW);

  while (p != FINGERPRINT_OK) {
    p = finger.getImage();
    if (p == FINGERPRINT_OK)
      
     sucesso();

      Serial.println("Imagem capturada");


    else if (p == FINGERPRINT_NOFINGER)
      ;
    else {
    
      erro();

      Serial.println("Erro ao capturar imagem");
      return p;

    }
  }

  // Converte a 2ª imagem em template (slot 2)
  p = finger.image2Tz(2);
  if (p != FINGERPRINT_OK) {
  
    erro();

    Serial.println("Erro ao converter imagem 2");
    return p;
 
  }

  // Combina os dois templates em um modelo final
  p = finger.createModel();
  if (p != FINGERPRINT_OK) {
  
    erro();

    Serial.println("Erro ao criar modelo");
    return p;

  }

  // Salva o modelo no endereço (ID) especificado
  p = finger.storeModel(id);
  if (p != FINGERPRINT_OK) {
  
    erro();

    Serial.println("Erro ao armazenar modelo");
    return p;

  }
  
  sucesso();

  Serial.println("Cadastro realizado com sucesso!");
  return 0;
}

}


//------------------------------------------------------------------

//Validação e localização da biometria digital para liberação de acesso

void validarDigital() {

 int16_t id = getFingerprintIDez();

  if (id >= 0) {
    // ID válido → digital reconhecida
    
    sucesso();

    Serial.print("ID: ");
    Serial.println(id);
    Serial.println("Usuário encontrado.\nAcesso liberado");
    // ── Ação: liberar acesso, abrir eletroímã, etc. ──

  }
  // id == -1 → sem correspondência, nada acontece

    else if (tecla == 'C') {
 
    cadastrarDigital();

  }

   else if (tecla == 'A') {

   acionarResponsavel();

   }

  else {
    
    erro();

    Serial.println("Usuário inexistente");
    Serial.println("Acione a entidade responsável ou tente novamente");
     
    Serial.println("Digite 'A' para acionar um responsável\n ou 'C' para realizar o cadastro ");

  }


}


//------------------------------------------------------------------

void destrancarPorta() {

/*função para liberação da porta através do módulo relé
  ele fará com que seja liberada uma carga de energia para
  as engrenagens que mantém a porta fechada e assim abri-la
  caso o acesso seja liberado. Caso contrário, ela continua
  fechada.*/

}

//------------------------------------------------------------------

/*As funções acionarResponsavel(), erro() e sucesso() foram feitas para
  minimizar linhas de código e otmimizar o sistema, facilitando a manutenção
  do código do sistema da porta automática.*/

//Função para acionar um responsável quando há tentativa de acesso inadequada ou problemas de acesso

void acionarResponsavel() {

Serial.println("Acionando responsável...");
Serial.println("Aguarde");

digitalWrite(ledYellow, HIGH);
tone(buzzer, 440);
delay(600);
digitalWrite(ledYellow, LOW);

}

//Função de erro
void erro() {

digitalWrite(ledRed, HIGH);
tone(buzzer, 200);
delay(600);
digitalWrite(ledRed, LOW);

}

//Função de sucesso - ação concluída, liberação, cadastro, etc.
void sucesso() {

digitalWrite(ledGreen, HIGH);
tone(buzzer, 1024);
delay(600);
digitalWrite(ledGreen, LOW);

}

//------------------------------------------------------------------



//setup para configurar cada componente
void setup() {
  
  //mostrando a inicialização do sistema visualmente
  digitalWrite(ledGreen, HIGH);
  digitalWrite(ledYellow, HIGH);
  digitalWrite(ledRed, HIGH);

  delay(500);

  digitalWrite(ledGreen, LOW);
  digitalWrite(ledYellow, LOW);
  digitalWrite(ledRed, LOW);


  //iniciando o monitor serial  
  Serial.begin(9600);
  
  //texto de introdução
  Serial.println("Entrada automática");

  //configurando o pino do servo
  servo1.attach(13);

  //definindo a posição inicial do servo
  servo1.write(90);

  //configurando pinos dos leds
  pinMode(ledRed, OUTPUT);
  pinMode(ledYellow, OUTPUT);
  pinMode(ledGreen, OUTPUT);

  //configurando o pino do buzzer
  pinMode(buzzer, OUTPUT);

  //configurando os pinos do sensor ultrassônico HC-SR04
  // pinMode(trig, OUTPUT);
  // pinMode(echo, INPUT);

  // Aguarda porta serial abrir
  while (!Serial);

   // Inicia comunicação com o sensor biométrico a 57600 bauds
  finger.begin(57600);            

  // Verifica se o sensor responde (password padrão: 0x00)
  if (finger.verifyPassword()) {
  
    digitalWrite(ledGreen,HIGH);
    tone(buzzer, 523);

    Serial.println("Sensor encontrado!");
    delay(500);
    noTone(buzzer);
    digitalWrite(ledGreen,LOW);

  } else {
    digitalWrite(ledRed,HIGH);
    tone(buzzer, 200);
    delay(500);

    Serial.println("Sensor não encontrado!");

    noTone(buzzer);
    digitalWrite(ledRed,LOW);
    // Bloqueia se o sensor não for detectado
    while (1);                      
  }

}


void loop() {



  //pegando o valor de cada tecla do teclado  
  char tecla = keypad.getKey();

  Serial.println("Pressione sua digital ou digite a senha");

  verificarPorta();

  //se a tecla for pressionada, mostra-se o valor da tecla correspondente
  //colocamos esse teste para verificar se o valor de cada tecla está correto
  if (tecla) {

    if (tecla == '#') {

    verificarSenha();

    }

    else if (tecla == '*') {

    senhaDigitada = "";
    Serial.println("Entrada limpa");

    }

    else {

    senhaDigitada += tecla;
    Serial.print("*");

    }

    Serial.print("Tecla pressionada: ");
    Serial.println(tecla);
  }

  validarDigital();

}