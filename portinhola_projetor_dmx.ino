
#include <WiFi.h>
#include <ArtnetWifi.h>
#include <ESP32Servo.h>

// ═══════════════════════════════════════════════════════════
// CONFIGURAÇÕES DE REDE
// ═══════════════════════════════════════════════════════════

const char* ssid = "eletra_tereza_2g";
const char* password = "Luzdatarde1";

// ═══════════════════════════════════════════════════════════
// CONFIGURAÇÕES ART-NET
// ═══════════════════════════════════════════════════════════

const int UNIVERSE = 0;       // Universe Art-Net (0-15)
const int CANAL_DMX = 10;      // Canal DMX (1-512)

// ═══════════════════════════════════════════════════════════
// CONFIGURAÇÕES DO SERVO
// ═══════════════════════════════════════════════════════════

const int SERVO_PIN = 18;     // GPIO do servo

// Configurações de movimento (ajustáveis via serial)
int velocidade = 1;           // Delay entre passos em ms (0=instantâneo, 1=rápido, 10=lento)
int passo = 10;               // Graus por movimento (1=suave, 10=muito rápido)

// ═══════════════════════════════════════════════════════════
// OBJETOS E VARIÁVEIS
// ═══════════════════════════════════════════════════════════

ArtnetWifi artnet;
Servo servo;

int anguloAtual = 0;          // Posição atual do servo
int anguloAlvo = 0;           // Posição desejada (definida pelo DMX)
int ultimoValorDMX = -1;      // Para detectar mudanças no DMX

// ═══════════════════════════════════════════════════════════
// SETUP
// ═══════════════════════════════════════════════════════════

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n\n════════════════════════════════════════");
  Serial.println("   SERVO SG90 - CONTROLE ART-NET");
  Serial.println("════════════════════════════════════════\n");
  
  // ─────────────────────────────────────────────────────────
  // Conexão WiFi
  // ─────────────────────────────────────────────────────────
  Serial.print("📡 Conectando ao WiFi");
  WiFi.begin(ssid, password);
  
  int tentativas = 0;
  while (WiFi.status() != WL_CONNECTED && tentativas < 30) {
    delay(500);
    Serial.print(".");
    tentativas++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println(" ✅ OK!");
    Serial.print("   IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\n❌ ERRO: Falha ao conectar WiFi!");
    Serial.println("   Verifique SSID e senha");
    while(1) delay(1000);
  }
  
  // ─────────────────────────────────────────────────────────
  // Inicialização Art-Net
  // ─────────────────────────────────────────────────────────
  Serial.println("\n🎬 Iniciando Art-Net...");
  artnet.begin();
  artnet.setArtDmxCallback(onDmxFrame);
  
  Serial.println("   ✅ Art-Net ativo");
  Serial.print("   Universe: ");
  Serial.println(UNIVERSE);
  Serial.print("   Canal DMX: ");
  Serial.println(CANAL_DMX);
  
  // ─────────────────────────────────────────────────────────
  // Inicialização do Servo
  // ─────────────────────────────────────────────────────────
  Serial.println("\n🔧 Iniciando servo...");
  servo.attach(SERVO_PIN);
  servo.write(0);
  anguloAtual = 0;
  anguloAlvo = 0;
  
  Serial.println("   ✅ Servo pronto em 0°");
  Serial.print("   GPIO: ");
  Serial.println(SERVO_PIN);
  
  // ─────────────────────────────────────────────────────────
  // Mostra configurações padrão
  // ─────────────────────────────────────────────────────────
  Serial.println("\n════════════════════════════════════════");
  Serial.println("CONFIGURAÇÕES PADRÃO:");
  Serial.print("Velocidade: ");
  Serial.print(velocidade);
  Serial.println("ms (muito rápido)");
  Serial.print("Passo:      ");
  Serial.print(passo);
  Serial.println("° (muito rápido)");
  Serial.println("════════════════════════════════════════");
  
  Serial.println("\n💡 COMANDOS SERIAL DISPONÍVEIS:");
  Serial.println("   v0-50  → Ajusta velocidade");
  Serial.println("   p1-10  → Ajusta passo");
  Serial.println("   info   → Mostra status");
  Serial.println("   s      → Sweep (teste)");
  
  Serial.println("\n🎮 AGUARDANDO COMANDOS DO RESOLUME...\n");
  Serial.println("════════════════════════════════════════\n");
}

// ═══════════════════════════════════════════════════════════
// CALLBACK ART-NET
// ═══════════════════════════════════════════════════════════
// Esta função é chamada automaticamente sempre que chega
// um pacote Art-Net do Resolume

void onDmxFrame(uint16_t universe, uint16_t length, uint8_t sequence, uint8_t* data) {
  // Verifica se é o universe correto
  if (universe != UNIVERSE) return;
  
  // Lê o valor do canal DMX (0-255)
  int valorDMX = data[CANAL_DMX - 1];
  
  // Converte DMX (0-255) para ângulo do servo (0-180°)
  anguloAlvo = map(valorDMX, 0, 255, 0, 180);
  
  // Mostra no Serial apenas quando o valor muda
  // Isso evita poluir o monitor com mensagens repetidas
  if (valorDMX != ultimoValorDMX) {
    Serial.print("[ART-NET] DMX: ");
    if (valorDMX < 10) Serial.print("  ");
    else if (valorDMX < 100) Serial.print(" ");
    Serial.print(valorDMX);
    Serial.print(" → ");
    if (anguloAlvo < 10) Serial.print("  ");
    else if (anguloAlvo < 100) Serial.print(" ");
    Serial.print(anguloAlvo);
    Serial.println("°");
    
    ultimoValorDMX = valorDMX;
  }
}

// ═══════════════════════════════════════════════════════════
// COMANDOS SERIAL (CONFIGURAÇÃO E DEBUG)
// ═══════════════════════════════════════════════════════════
// Os comandos serial servem apenas para ajustar parâmetros
// O controle do servo é feito exclusivamente via Art-Net

void processarSerial() {
  if (Serial.available() > 0) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    
    // INFO - Mostra status atual
    if (cmd == "info" || cmd == "i") {
      Serial.println("\n════════════════════════════════════════");
      Serial.println("CONFIGURAÇÕES ATUAIS:");
      Serial.print("Velocidade: ");
      Serial.print(velocidade);
      Serial.print("ms ");
      if (velocidade == 0) Serial.println("(instantâneo)");
      else if (velocidade <= 2) Serial.println("(muito rápido)");
      else if (velocidade <= 5) Serial.println("(rápido)");
      else Serial.println("(suave/lento)");
      
      Serial.print("Passo:      ");
      Serial.print(passo);
      Serial.print("° ");
      if (passo == 1) Serial.println("(suave)");
      else if (passo <= 5) Serial.println("(rápido)");
      else Serial.println("(muito rápido)");
      
      Serial.print("Posição:    ");
      Serial.print(anguloAtual);
      Serial.println("°");
      Serial.print("Alvo:       ");
      Serial.print(anguloAlvo);
      Serial.println("°");
      Serial.print("WiFi:       ");
      Serial.println(WiFi.status() == WL_CONNECTED ? "Conectado ✅" : "Desconectado ❌");
      Serial.print("IP:         ");
      Serial.println(WiFi.localIP());
      Serial.println("════════════════════════════════════════\n");
      return;
    }
    
    // VELOCIDADE - Ajusta delay entre movimentos (v0 a v50)
    if (cmd.startsWith("v") || cmd.startsWith("V")) {
      int novaVel = cmd.substring(1).toInt();
      if (novaVel >= 0 && novaVel <= 50) {
        velocidade = novaVel;
        Serial.print("⚡ Velocidade: ");
        Serial.print(velocidade);
        Serial.print("ms ");
        if (velocidade == 0) Serial.println("(instantâneo)");
        else if (velocidade <= 2) Serial.println("(muito rápido)");
        else if (velocidade <= 5) Serial.println("(rápido)");
        else Serial.println("(suave/lento)");
        Serial.println();
      } else {
        Serial.println("❌ Use v0 a v50\n");
      }
      return;
    }
    
    // PASSO - Ajusta quantos graus move por vez (p1 a p10)
    if (cmd.startsWith("p") || cmd.startsWith("P")) {
      int novoPasso = cmd.substring(1).toInt();
      if (novoPasso >= 1 && novoPasso <= 10) {
        passo = novoPasso;
        Serial.print("📐 Passo: ");
        Serial.print(passo);
        Serial.print("° ");
        if (passo == 1) Serial.println("(suave)");
        else if (passo <= 5) Serial.println("(rápido)");
        else Serial.println("(muito rápido)");
        Serial.println();
      } else {
        Serial.println("❌ Use p1 a p10\n");
      }
      return;
    }
    
    // SWEEP - Teste de movimento completo
    if (cmd == "s" || cmd == "S") {
      Serial.println("\n[SWEEP] Teste de movimento 0° → 180°");
      for (int i = 0; i <= 180; i += 10) {
        servo.write(i);
        anguloAtual = i;
        anguloAlvo = i;
        Serial.print(i);
        Serial.print("° ");
        delay(300);
      }
      Serial.println("\n[SWEEP] Completo!\n");
      return;
    }
    
    // HELP
    if (cmd == "h" || cmd == "?") {
      Serial.println("\n════════════════════════════════════════");
      Serial.println("COMANDOS DISPONÍVEIS:");
      Serial.println("  v0-50  → Ajusta velocidade");
      Serial.println("           (v0=instantâneo, v1=rápido, v10=lento)");
      Serial.println("  p1-10  → Ajusta passo");
      Serial.println("           (p1=suave, p5=rápido, p10=muito rápido)");
      Serial.println("  info   → Mostra configurações");
      Serial.println("  s      → Sweep (teste 0-180°)");
      Serial.println("  h/?    → Esta ajuda");
      Serial.println("════════════════════════════════════════\n");
      return;
    }
    
    // Comando não reconhecido
    Serial.print("❌ Comando '");
    Serial.print(cmd);
    Serial.println("' não reconhecido. Digite 'h' para ajuda.\n");
  }
}

// ═══════════════════════════════════════════════════════════
// LOOP PRINCIPAL
// ═══════════════════════════════════════════════════════════

void loop() {
  // Processa pacotes Art-Net vindos do Resolume
  artnet.read();
  
  // Processa comandos de configuração via Serial
  processarSerial();
  
  // Move o servo suavemente em direção ao ângulo alvo
  // O ângulo alvo é definido pelo Art-Net (Resolume)
  if (anguloAtual != anguloAlvo) {
    // Calcula o próximo movimento
    int diferenca = anguloAlvo - anguloAtual;
    int movimento;
    
    if (abs(diferenca) < passo) {
      // Se está perto do alvo, vai direto para ele
      movimento = diferenca;
    } else {
      // Senão, move pelo tamanho do passo configurado
      movimento = (diferenca > 0) ? passo : -passo;
    }
    
    anguloAtual += movimento;
    servo.write(anguloAtual);
    
    // Informa quando chegou no destino
    if (anguloAtual == anguloAlvo) {
      Serial.print("✅ Posição: ");
      Serial.print(anguloAtual);
      Serial.println("°\n");
    }
    
    delay(velocidade);
  }
}