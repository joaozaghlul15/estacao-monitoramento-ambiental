Projeto:
    Estação de Monitoramento Ambiental Inteligente

        Este projeto consiste no desenvolvimento de uma estação de monitoramento ambiental inteligente, capaz de realizar leitura de variaveis ambientais e fornecer alertas visuais e sonoros conforme as condições identificadas.
        O sistema tem com objetivo monitorar temperatura,  umidade relativa do ar e pressão atimosferica, além de calcular o indice de calor para identificar situações de maior desconforto termico.

Equipe:

    João Pedro Sousa Zaghlul --> 12221EBI018
    Julia Barbosa Okuzono --> 12121EAU015
    Ryan Carlos Bruno Oliveira --> 12221EAU002


Funcionalidades Previstas:
    Leitura de temperatura e umidade (AHT20) e de pressão atmosférica (BMP280) a cada 2 s.
    Cálculo do índice de calor (equações da NOAA/Rothfusz, em aritmética inteira).
    Cinco telas no display OLED.
    Sinalização por LEDs verde, amarelo e vermelho.
    Alertas sonoros por buzzer na inicialização, reinicializção, e que também servem de lembrete de hidratação.
    Botões para silenciar o alerta, trocar de tela e reconfigurar os sensores.
    Detecção de falha nos sensores, com código de erro na tela e nova tentativa de inicialização.

Funcionamento:

    Nosso sistema funciona da seguinte maneira: apos a alimentação do sistema o oled apresenta uma tela ilustrativa escrita "Iniciando Sistema" que dura 15s, durante esse tempo o buzzer aciona 3 vezes, como ua maneira de avisar que o sistema esta ligando, uma em 5s outra em 10s e por ultimo em 15s, acompanhando o oled. 
    Após os 15s iniciais, o oled começa a mostrar os dados que estamos medindo a partir de um modulo densor AHT20 + BMEP280, que são: temperatura, umidade e pressão, alem do resultado do calculo do indice de calor IC. Essas informações foram organizadas para serem compartilhadas com o usuario em 4 diferentes telas e uma ultima que mostra o status do alerta,podendo ser: normal, moderado ou elevado, e a função dos botões. As 4 telas sao divididas em:
        1. Temperatura e Indice de calor;
        2. Umidade e Pressão;
        3. Temperatura e Umidade;
        4. Todas as medições;
    As faixas de temperatura para cada nivel foi registrada por nos, definidas como normal para IC < 27°C, moderada no intervalo 27°C < IC < 32°C e elvado com IC > 32, ela e baseada no indice de calor, que e calculado a partir da temperatura e da umidade utilizando as formulas de equações da NOAA e Rothfusz da seguinte maneira:
        1. A temperatura medida (°C) é convertida para °F, porque os coeficientes da NOAA são definidos nessa unidade.
        2. Primeiro aplica-se a fórmula simples, `IC = 1,1·T − 10,3 + 0,047·UR`, com T em °F e UR em %.
        3. Se a média entre esse resultado e a temperatura for de 80 °F (26,7 °C) ou mais, o IC é recalculado com a equação de Rothfusz, uma regressão de 9 termos que combina T e UR. Nesse caso também são aplicados os ajustes da NOAA para ar muito seco (UR < 13%) e muito úmido (UR > 85%).
        4. O resultado é convertido de volta para °C.


    
Hardware:

    STM322F411 Black Pill --> Unidade Central de Processamento.
    BME280 --> Sensor de Medição de Temperatura, Umidade Relativa e Pressão Atmosferica
    LED SSD1306 --> Display Led para a Exibição das Informações do Sistema
    LED Verde --> Indicação de Temperatura e índice de calor em condição normal
    LED Vermelho --> Alerta de temperatura ou indice de calor elevado
    LED Amarelo --> Lembrete de hidratação em condições de maior calor (tem dois tipos de indicação quue varia de accordo com a temperatura, Aceso -> 27 °C a 31,9 °C; Piscando -> => 32 °C)
    Buzzer ativo 3,3V --> Emissão de Alerta Sonoro (temperaturas baixas e normais permanece desligado, na faixa de 27 °C a 31,9 °C ele emite 1 bipe a cada intervalo de 60 minutos, servindo como aviso de temperatura e lembrete parrra o consumo d'agua. Já em temperaturaas altas => 32 °C ele emite três bipes curtos a cada intervalo de 30 minutos)
    Transistor NPN BC337 --> acionamento do buzzeer
    Botão 1 Tactavel --> Interação com o usuario (Silenciar o boozzer, mas apenas na faixa de temperatura que ele se encontra no momento do acionamento, sempre que muda de faixa ele reinicia)
    Botâo 2 Tactavel --> Interação com o Usuario (1 click <2s Alterna as informações apresentadas no OLED; 1 click =>5s reinicia e reconfigura o sensor de temperatura e imprimi uma mensagem de reinicialização)
    Resistores de 220Ω (3U) --> Limmitação de corrente dos LEDs
    Resistor de 1 kΩ --> Limitação da corrente da base do transistor
    Resistores de 10 kΩ (2 unidades) --> Pull-up do barramento I²C, se o mudulo nao possuir
    2 Capacitores de 100 nF --> Desaclopamento da alimentação (1 para o conector do BME280 e 1 para o conector do OLED SSD1306)
    Capacitor de 10 µF --> Estabilização local da alimentação
    Headers fêmea 1×20 --> Conexão da Black Piill a PCB
    

Ferramentas de Desenvolvimento:

    Ubuntu (WSL)
    Visual Studio Code
    ARM GCC (arm-none-eabi-gcc)
    GNU Make
    GDB (gdb-multiarch)
    OpenOCD
    Git e GitHub
    A decidir(Esquematico e PCB)

Organização do Repositorio:

       estacao-monitoramento-ambiental/
    ├── docs/
    ├── firmware/
    │   ├── Makefile
    │   ├── main.c
    │   ├── startup.c
    │   ├── stm32f411-flash.ld
    │   ├── armv7m/    (nucleo Cortex-M: registradores, SysTick)
    │   ├── stm32/     (registradores e drivers do chip)
    │   ├── bsp/       (clock e mapa de pinos da placa)
    │   ├── hal/       (API estilo Arduino e barramento I2C)
    │   ├── drivers/   (LEDs, botoes, buzzer, BME280 e SSD1306)
    │   ├── app/       (indice de calor, alertas e telas)
    │   └── tests/     (testes executados no PC)
    ├── hardware/
    │   ├── pcb/
    │   └── schematic/
    └── README.md

Desenvolvimento:

Mapa de Pinos do STM32:

    PB6 --> I2C1 SCL (BME280 e SSD1306)
    PB7 --> I2C1 SDA (BME280 e SSD1306)
    PB0 --> Botao 1 (pull-up interno, ativo em GND)
    PB1 --> Botao 2 (pull-up interno, ativo em GND)
    PA1 --> LED Verde
    PA2 --> LED Vermelho
    PA3 --> LED Amarelo
    PB8 --> Buzzer (via transistor BC337)
    PA13 / PA14 --> SWDIO / SWCLK (gravacao e depuracao)

Digrama de funcionamento do sistema:

Status do projeto:

    - [x] Criação do repositório GitHub.
    - [x] Configuração inicial do ambiente Ubuntu.
    - [x] Organização inicial das pastas.
    - [x] Desenvolvimento do esquemático eletrônico.
    - [ ] Desenvolvimento da PCB.
    - [ ] Implementação do firmware.
    - [ ] Integração dos componentes.
    - [ ] Testes e validação.
    - [ ] Documentação final.
