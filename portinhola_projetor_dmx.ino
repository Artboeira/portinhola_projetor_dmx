/*
 * ════════════════════════════════════════════════════════════
 *  TESTE SERVO - APENAS SERIAL (COM VELOCIDADE AJUSTÁVEL)
 * ════════════════════════════════════════════════════════════
 */

#include <WiFi.h>
#include <ESP32Servo.h>

// ═══════════════════════════════════════════════════════════
// CONFIGURAÇÕES
// ═══════════════════════════════════════════════════════════

const char* ssid = "SeuWiFi";
const char* password = "SuaSenha";

const int SERVO_PIN = 18;

// VELOCIDADE: quanto MENOR, mais RÁPIDO
// 0 = instantâneo
// 1 = muito rápido
// 5 = médio (padrão)
// 10 = suave/lento
int velocidade = 1;  // VELOCIDADE PADRÃO (mais rápida!)

// PASSO: quantos graus move por vez
// 1 = suave (padrão)
// 2 = 2x mais rápido
// 5 = 5x mais rápido
// 10 = muito rápido mas menos suave
int passo = 1;

// ═══════════════════════════════════════════════════════════
// VARIÁVEIS
// ═══════════════════════════════════════════════════════════

Servo servo;
int anguloAtual = 0;
int anguloAlvo = 0;

// ═══════════════════════════════════════════════════════════
// SETUP
// ═══════════════════════════════════════════════════════════

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n════════════════════════════════════════");
  Serial.println("   TESTE SERVO - CONTROLE SERIAL");
  Serial.println("════════════════════════════════════════\n");
  
  // WiFi
  Serial.print("Conectando WiFi...");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println(" OK!");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
  
  // Servo
  Serial.println("Iniciando servo...");
  servo.attach(SERVO_PIN);
  servo.write(0);
  anguloAtual = 0;
  anguloAlvo = 0;
  Serial.println("Servo: OK em 0°");
  
  Serial.println("\n════════════════════════════════════════");
  Serial.println("COMANDOS:");
  Serial.println("  0-255    → Move servo");
  Serial.println("  s        → Sweep");
  Serial.println("  v0-50    → Ajusta velocidade (v0=instantâneo, v5=médio)");
  Serial.println("  p1-10    → Ajusta passo (p1=suave, p5=rápido)");
  Serial.println("  info     → Mostra configurações");
  Serial.println("════════════════════════════════════════");
  Serial.print("Velocidade atual: ");
  Serial.print(velocidade);
  Serial.print("ms | Passo: ");
  Serial.print(passo);
  Serial.println("°\n");
}

// ═══════════════════════════════════════════════════════════
// LOOP
// ═══════════════════════════════════════════════════════════

void loop() {
  // Processa Serial
  if (Serial.available() > 0) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    
    // INFO
    if (cmd == "info" || cmd == "i") {
      Serial.println("\n════════════════════════════════════════");
      Serial.println("CONFIGURAÇÕES ATUAIS:");
      Serial.print("Velocidade: ");
      Serial.print(velocidade);
      Serial.println("ms (0=instantâneo, 5=médio, 10=lento)");
      Serial.print("Passo:      ");
      Serial.print(passo);
      Serial.println("° (1=suave, 5=rápido, 10=muito rápido)");
      Serial.print("Posição:    ");
      Serial.print(anguloAtual);
      Serial.println("°");
      Serial.print("Alvo:       ");
      Serial.print(anguloAlvo);
      Serial.println("°");
      Serial.println("════════════════════════════════════════\n");
      return;
    }
    
    // AJUSTAR VELOCIDADE (v0 a v50)
    if (cmd.startsWith("v") || cmd.startsWith("V")) {
      int novaVel = cmd.substring(1).toInt();
      if (novaVel >= 0 && novaVel <= 50) {
        velocidade = novaVel;
        Serial.print("⚡ Velocidade ajustada para ");
        Serial.print(velocidade);
        Serial.println("ms");
        if (velocidade == 0) Serial.println("   → INSTANTÂNEO!");
        else if (velocidade <= 2) Serial.println("   → Muito rápido");
        else if (velocidade <= 5) Serial.println("   → Rápido");
        else if (velocidade <= 10) Serial.println("   → Médio");
        else Serial.println("   → Suave/Lento");
        Serial.println();
      } else {
        Serial.println("❌ Use v0 a v50\n");
      }
      return;
    }
    
    // AJUSTAR PASSO (p1 a p10)
    if (cmd.startsWith("p") || cmd.startsWith("P")) {
      int novoPasso = cmd.substring(1).toInt();
      if (novoPasso >= 1 && novoPasso <= 10) {
        passo = novoPasso;
        Serial.print("📐 Passo ajustado para ");
        Serial.print(passo);
        Serial.println("°");
        if (passo == 1) Serial.println("   → Movimento mais suave");
        else if (passo <= 3) Serial.println("   → Movimento rápido e suave");
        else if (passo <= 5) Serial.println("   → Movimento rápido");
        else Serial.println("   → Movimento muito rápido (menos suave)");
        Serial.println();
      } else {
        Serial.println("❌ Use p1 a p10\n");
      }
      return;
    }
    
    // SWEEP
    if (cmd == "s" || cmd == "S") {
      Serial.println("\n[SWEEP] Iniciando...");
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
    
    // VALOR 0-255
    int valor = cmd.toInt();
    if (valor >= 0 && valor <= 255) {
      anguloAlvo = map(valor, 0, 255, 0, 180);
      
      Serial.print("DMX ");
      Serial.print(valor);
      Serial.print(" → ");
      Serial.print(anguloAlvo);
      Serial.println("°");
    }
  }
  
  // Move servo
  if (anguloAtual != anguloAlvo) {
    // Calcula próximo passo
    int diferenca = anguloAlvo - anguloAtual;
    int movimento;
    
    if (abs(diferenca) < passo) {
      // Se está perto do alvo, vai direto
      movimento = diferenca;
    } else {
      // Senão, move pelo passo definido
      movimento = (diferenca > 0) ? passo : -passo;
    }
    
    anguloAtual += movimento;
    servo.write(anguloAtual);
    
    // Chegou no alvo
    if (anguloAtual == anguloAlvo) {
      Serial.print("✅ ");
      Serial.print(anguloAtual);
      Serial.println("°\n");
    }
    
    delay(velocidade);
  }
}