# Estação de Monitoramento Ambiental Inteligente

## 1. Apresentação do Projeto

### Nome do Projeto

Estação de Monitoramento Ambiental Inteligente

### Resumo

O projeto consiste no desenvolvimento de uma estação de monitoramento ambiental embarcada baseada no microcontrolador STM32F411 ("Black Pill"), destinada à aquisição periódica de variáveis ambientais, cálculo do Índice de Calor (IC) por equações da NOAA / Rothfusz em aritmética inteira e sinalização visual, textual e sonora conforme o nível de desconforto térmico. As leituras e avisos são apresentados em um display OLED SSD1306, complementados por três LEDs indicadores, um buzzer ativo acionado via transistor NPN e dois botões táteis para interação com o usuário.

### Objetivo

Monitorar continuamente temperatura ambiente, umidade relativa do ar (UR) e pressão atmosférica, calculando o índice de calor para identificar situações de desconforto térmico e emitir alertas visuais, sonoros e lembretes de hidratação de forma clara e responsiva.

### Equipe

| Nome                       | Matrícula   |
| -------------------------- | ----------- |
| João Pedro Sousa Zaghlul   | 12221EBI018 |
| Julia Barbosa Okuzono      | 12121EAU015 |
| Ryan Carlos Bruno Oliveira | 12221EAU002 |

## 2. Descrição Geral do Funcionamento

### Inicialização do Sistema

Assim que o sistema é energizado, o display OLED exibe a tela "Iniciando Sistema" durante 15 segundos. Nesse período inicial, o buzzer emite 3 sinais sonoros sincronizados com a inicialização: aos 5 s, aos 10 s e aos 15 s. Concluída essa etapa, o sistema passa a exibir os dados ambientais e os estados de alerta.

### Aquisição das Variáveis Ambientais

A aquisição das grandezas ocorre a cada 2 segundos a partir do módulo sensor (AHT20 para temperatura e umidade relativa; BMP280 para pressão atmosférica). As leituras alimentam o cálculo do índice de calor, a classificação do nível de alerta e a atualização das telas do OLED. Caso ocorra falha de comunicação ou leitura nos sensores, o sistema deve identificar a condição, exibir código de erro na tela e tentar reinicializar os sensores.

### Cálculo do Índice de Calor

A partir da temperatura medida (°C) e da umidade relativa (%), o sistema calcula o Índice de Calor (IC) seguindo as equações da NOAA / Rothfusz em aritmética inteira:

1. Conversão da temperatura de °C para °F, pois os coeficientes da NOAA são definidos em graus Fahrenheit.
2. Aplicação da fórmula simples inicial em °F e umidade relativa (%).
3. Verificação do limiar de 80 °F (aproximadamente 26,7 °C): caso a média entre o valor da fórmula simples e a temperatura em °F seja igual ou superior a 80 °F, aplica-se a regressão polinomial de Rothfusz em °F, incluindo os ajustes da NOAA para condições de ar muito seco ou muito úmido.
4. Conversão do resultado final de volta para °C.

### Classificação dos Níveis de Alerta

Com base no Índice de Calor (IC) em °C, o sistema classifica o cenário térmico em três faixas (padronizando os limites contíguos para evitar ambiguidades entre 31,9 °C e 32 °C):

| Nível de Alerta | Faixa de Índice de Calor (IC) | Comportamento do Sistema |
| --------------- | ----------------------------- | ------------------------ |
| **Normal**      | Abaixo de 27 °C               | Buzzer desligado; LED verde aceso; LED amarelo apagado; LED vermelho apagado. |
| **Moderado**    | De 27 °C até abaixo de 32 °C  | Buzzer emite 1 bipe a cada 1 minuto (lembrete de hidratação); LED amarelo aceso direto; OLED exibe "Beba Agua!" quando acionado. |
| **Elevado**     | A partir de 32 °C             | Buzzer emite 1 bipe curto a cada 30 segundos; LED vermelho aceso direto e LED amarelo piscando; OLED exibe "Beba Agua!". |

> **Nota de consistência de faixas:** No rascunho original constam referências a 31,9 °C e IC > 32 °C. Recomenda-se adotar no firmware as faixas contíguas IC < 27 °C (Normal), 27 °C <= IC < 32 °C (Moderado) e IC >= 32 °C (Elevado) para que nenhum valor fique sem classificação ou gere oscilação indevida na fronteira.

### Funcionamento dos LEDs, Buzzer e Botões

- **LEDs:** Sinalizam visualmente o estado térmico (verde para condição normal, amarelo para atenção/hidratação — fixo na faixa moderada e intermitente na faixa elevada — e vermelho para condição elevada).
- **Buzzer:** Atua na inicialização (3 bipes em 5 s, 10 s e 15 s) e como lembrete sonoro de hidratação nas faixas moderada (a cada 60 s) e elevada (a cada 30 s). Quando o alerta sonoro é disparado, o OLED exibe "Beba Agua!".
- **Botão 1 (PB0):** Silencia o buzzer na faixa de temperatura atual e exibe "Buzzer Mute!" no OLED. Caso o sistema mude de faixa de temperatura, o silenciamento é redefinido e o alerta volta a operar normalmente.
- **Botão 2 (PB1):**
  - **Clique curto (menos de 2 s):** Alterna entre as 5 telas do display OLED:
    1. Temperatura e Índice de Calor;
    2. Umidade e Pressão;
    3. Temperatura e Umidade;
    4. Todas as medições;
    5. Status do alerta (Normal, Moderado ou Elevado) e resumo da função dos botões.
  - **Clique longo (5 s ou mais):** Reinicia o sistema, reconfigura os sensores e exibe "Reiniciando Sistema" no OLED.

## 3. Arquitetura de Hardware

- **Microcontrolador:** Placa STM32F411 ("Black Pill"), núcleo ARM Cortex-M4, atuando como unidade central de processamento e controle.
- **Sensores:** Módulo combinado AHT20 (temperatura e umidade relativa) e BMP280 (pressão atmosférica e temperatura), comunicando-se via barramento I²C.
- **Display:** Display OLED SSD1306 (I²C) para apresentação das 5 telas de dados, alertas e mensagens de status.
- **LEDs e Buzzer:**
  - **LED Verde:** Condição térmica normal.
  - **LED Amarelo:** Alerta/lembrete de hidratação (aceso na faixa moderada; piscando na faixa elevada).
  - **LED Vermelho:** Condição térmica elevada.
  - **Buzzer ativo (3,3 V):** Emissão de alertas sonoros, acionado por transistor NPN BC337 para isolar e amplificar a corrente em relação ao pino do MCU.
- **Componentes Auxiliares:**
  - **3 resistores de 220 Ω:** Limitação de corrente para os LEDs verde, amarelo e vermelho.
  - **1 resistor de 1 kΩ:** Limitação de corrente de base do transistor NPN BC337.
  - **2 resistores de 10 kΩ:** Pull-up do barramento I²C (caso o módulo não possua resistores embarcados).
  - **2 capacitores cerâmicos de 100 nF:** Desacoplamento de alimentação próximos aos conectores do sensor e do display OLED SSD1306.
  - **1 capacitor eletrolítico/cerâmico de 10 µF:** Estabilização local da alimentação.
  - **Headers fêmea 1×20:** Montagem e conexão removível da placa Black Pill na PCB.

### Mapa de Pinos do STM32F411

| Pino STM32  | Função / Periférico | Observações |
| ----------- | ------------------- | ----------- |
| PB6         | I2C1_SCL            | Clock I²C compartilhado (sensor e OLED SSD1306) |
| PB7         | I2C1_SDA            | Dados I²C compartilhado (sensor e OLED SSD1306) |
| PB0         | Botão 1             | Pull-up interno habilitado, ativo em nível baixo (GND); silencia buzzer na faixa atual |
| PB1         | Botão 2             | Pull-up interno habilitado, ativo em nível baixo (GND); clique curto troca tela, clique longo (5 s ou mais) reinicia |
| PA1         | LED Verde           | Indicação de condição normal (via resistor de 220 Ω) |
| PA2         | LED Vermelho        | Indicação de condição elevada (via resistor de 220 Ω) |
| PA3         | LED Amarelo         | Indicação de hidratação/atenção (via resistor de 220 Ω) |
| PB8         | Buzzer              | Acionamento via transistor NPN BC337 (resistor de base de 1 kΩ) |
| PA13 / PA14 | SWDIO / SWCLK       | Interface de gravação e depuração via OpenOCD / GDB |

## 4. Arquitetura de Firmware

### Organização das Camadas

O firmware segue uma divisão modular em camadas para separar detalhes de hardware, abstração de periféricos, drivers de dispositivos e lógica da aplicação:

- **`armv7m/`:** Definições e rotinas específicas da arquitetura ARMv7-M (exceções, interrupções e núcleo).
- **`stm32/`:** Definições de registradores, mapas de memória e suporte específico da família STM32F411.
- **`hal/`:** Camada de abstração de hardware para periféricos do microcontrolador (GPIO, I²C, temporizadores).
- **`bsp/`:** Board Support Package — mapeamento concreto da placa/PCB (pinos dos LEDs, botões, buzzer e barramento da estação).
- **`drivers/`:** Drivers dos dispositivos externos (sensores de temperatura/umidade/pressão e display OLED SSD1306).
- **`app/`:** Lógica principal da aplicação (máquina de estados de inicialização, leitura periódica de 2 s, cálculo inteiro do índice de calor, classificação de faixas, debounce e detecção de clique curto/longo, controle de alertas e gerenciamento das 5 telas).
- **`tests/`:** Rotinas e casos de teste do firmware.

### Organização dos Arquivos

```text
estacao-monitoramento-ambiental/
├── .gitignore
├── README.md
├── docs/
├── firmware/
│   ├── Makefile
│   ├── main.c
│   ├── startup.c
│   ├── stm32f411-flash.ld
│   ├── armv7m/
│   │   ├── inc/
│   │   └── src/
│   ├── stm32/
│   │   ├── inc/
│   │   └── src/
│   ├── bsp/
│   │   ├── inc/
│   │   └── src/
│   ├── hal/
│   │   ├── inc/
│   │   └── src/
│   ├── drivers/
│   │   ├── inc/
│   │   └── src/
│   ├── app/
│   │   ├── inc/
│   │   └── src/
│   └── tests/
└── hardware/
    ├── pcb/
    └── schematic/
```

### Fluxo de Execução do Firmware

1. **Reset e Startup (`startup.c` + `stm32f411-flash.ld`):** Inicialização da pilha, cópia de `.data`, limpeza de `.bss` e salto para `main.c`.
2. **Inicialização de Hardware e Periféricos:** Configuração de clock, pinos GPIO, barramento I²C, timers/base de tempo e inicialização dos sensores e display OLED.
3. **Sequência de Boot (15 s):** Exibição de "Iniciando Sistema" no OLED com acionamentos do buzzer em 5 s, 10 s e 15 s.
4. **Laço Principal (`app`):**
   - Lê os sensores a cada 2 s e verifica eventuais falhas (exibindo código de erro e tentando reconfigurar em caso de falha).
   - Calcula o Índice de Calor e atualiza o nível de alerta (Normal, Moderado ou Elevado).
   - Trata os eventos dos botões 1 e 2 (silenciamento com reset ao trocar de faixa, troca de tela por clique curto e reinicialização por clique longo de 5 s ou mais).
   - Atualiza LEDs, buzzer (respeitando silenciamento e temporizações de 60 s e 30 s) e a tela ativa do OLED.

## 5. Desenvolvimento e Implementação

- **Inicialização do Microcontrolador:** Configuração do vetor de interrupções, seções de memória via linker script (`stm32f411-flash.ld`), rotina de startup (`startup.c`) e configuração de clock e periféricos.
- **GPIO:** Configuração de PA1, PA2, PA3 e PB8 como saídas digitais, e PB0 e PB1 como entradas com resistor de pull-up interno ativado (lógica ativa em nível baixo para GND).
- **Temporização:** Base de tempo determinística para cadência de 2 s na leitura dos sensores, janela de 15 s na inicialização (bipes em 5 s, 10 s e 15 s), intervalos de 1 min e 30 s para lembretes sonoros/hidratação, e medição de duração de pressionamento dos botões (clique curto menor que 2 s; clique longo de 5 s ou mais).
- **Botões, LEDs e Buzzer:** Tratamento de debounce nos botões táteis, lógica de bloqueio/desbloqueio do buzzer por faixa de temperatura, controle de estado fixo/intermitente dos LEDs e comutação do transistor BC337.
- **Comunicação I²C:** Operação do barramento I2C1 (PB6 / PB7) com resistores de pull-up de 10 kΩ e capacitores de desacoplamento de 100 nF para comunicação estável com sensores e OLED.
- **Drivers dos Sensores:** Leitura periódica de temperatura, umidade relativa e pressão atmosférica, tratamento de erros de barramento/leitura e rotina de reconfiguração na inicialização ou reinicialização.
- **Driver do OLED:** Renderização das 5 telas de monitoramento e status, além das mensagens de "Iniciando Sistema", "Buzzer Mute!", "Beba Agua!", "Reiniciando Sistema" e códigos de falha dos sensores.
- **Aplicação e Integração:** A ser concluída nas próximas etapas do projeto (o desenvolvimento da PCB, a implementação completa do firmware e a integração dos componentes ainda estão em aberto no status atual).

## 6. Cálculo do Índice de Calor

### Equações NOAA / Rothfusz

O cálculo segue o procedimento da NOAA baseado na equação de regressão de Rothfusz:

1. **Conversão para °F:** A temperatura em graus Celsius ($T_C$) é convertida para Fahrenheit ($T_F$):

$$T_F = \frac{9}{5} T_C + 32$$

2. **Fórmula Simples Inicial:** Com $T_F$ em °F e a umidade relativa $RH$ em percentual (0 a 100):

$$HI_{\text{simples}} = 1{,}1 \cdot T_F - 10{,}3 + 0{,}047 \cdot RH$$

3. **Condição para Rothfusz e Ajustes NOAA:** Calcula-se a média entre $HI_{\text{simples}}$ e $T_F$. Se essa média for igual ou superior a 80 °F (aproximadamente 26,7 °C), avalia-se a regressão completa de Rothfusz em °F:

$$HI = c_1 + c_2 T_F + c_3 RH + c_4 T_F RH + c_5 T_F^2 + c_6 RH^2 + c_7 T_F^2 RH + c_8 T_F RH^2 + c_9 T_F^2 RH^2$$

   onde os coeficientes padrão da NOAA são:

   - $c_1 = -42{,}379$
   - $c_2 = 2{,}04901523$
   - $c_3 = 10{,}14333127$
   - $c_4 = -0{,}22475541$
   - $c_5 = -6{,}83783 \times 10^{-3}$
   - $c_6 = -5{,}481717 \times 10^{-2}$
   - $c_7 = 1{,}22874 \times 10^{-3}$
   - $c_8 = 8{,}5282 \times 10^{-4}$
   - $c_9 = -1{,}99 \times 10^{-6}$

   (Aplicam-se ainda os ajustes da NOAA para umidade muito baixa, abaixo de 13% com temperaturas na faixa aplicável, e umidade muito alta, acima de 85% com temperaturas na faixa aplicável, conforme a formulação oficial).

4. **Conversão de Volta para °C:** O valor resultante em °F é convertido para Celsius:

$$T_C = \frac{5}{9} (HI - 32)$$

### Conversões de Unidades e Aritmética Utilizada

O cálculo é executado em aritmética inteira (utilizando ponto fixo / escala inteira para preservar precisão sem depender de operações de ponto flutuante pesadas no núcleo), convertendo de °C para °F no início e de °F para °C ao final.

### Critérios de Classificação

- **Normal:** $\text{IC} < 27\text{ }^\circ\text{C}$
- **Moderado:** $27\text{ }^\circ\text{C} \le \text{IC} < 32\text{ }^\circ\text{C}$
- **Elevado:** $\text{IC} \ge 32\text{ }^\circ\text{C}$

## 7. Projeto Eletrônico

### Esquemático

O esquemático eletrônico contempla o microcontrolador STM32F411 Black Pill (via headers fêmea 1×20), barramento I²C com resistores de pull-up de 10 kΩ, capacitores de desacoplamento de 100 nF e estabilização de 10 µF, três LEDs com resistores limitadores de 220 Ω, estágio de acionamento do buzzer com transistor NPN BC337 e resistor de base de 1 kΩ, além dos botões táteis de interação.

### PCB

O layout da placa de circuito impresso está armazenado em `hardware/pcb/`, em consonância com o esquemático em `hardware/schematic/`.

### Fotografias e Visualizações do Projeto

As capturas de tela e registros visuais encontram-se em `docs/Imagens/`.

#### Esquemático completo

![Esquemático completo](docs/Imagens/Captura%20de%20tela%202026-12-15%20141334.png)

#### Blocos do esquemático

| | |
| --- | --- |
| **Sensor de Temperatura (AHT20 + BMP280)**<br>![Sensor de Temperatura (AHT20 + BMP280)](docs/Imagens/Captura%20de%20tela%202026-12-15%20141513.png) | **Display OLED SSD1306**<br>![Display OLED SSD1306](docs/Imagens/Captura%20de%20tela%202026-12-15%20141519.png) |
| **Buzzer**<br>![Buzzer](docs/Imagens/Captura%20de%20tela%202026-12-15%20141525.png) | **Botão 1**<br>![Botão 1](docs/Imagens/Captura%20de%20tela%202026-12-15%20141530.png) |
| **Botão 2**<br>![Botão 2](docs/Imagens/Captura%20de%20tela%202026-12-15%20141549.png) | **LED Verde**<br>![LED Verde](docs/Imagens/Captura%20de%20tela%202026-12-15%20141535.png) |
| **LED Vermelho**<br>![LED Vermelho](docs/Imagens/Captura%20de%20tela%202026-12-15%20141539.png) | **LED Amarelo**<br>![LED Amarelo](docs/Imagens/Captura%20de%20tela%202026-12-15%20141544.png) |
| **Microcontrolador STM32F411**<br>![Microcontrolador STM32F411](docs/Imagens/Captura%20de%20tela%202026-12-15%20141600.png) |   |

#### PCB

![Layout da PCB](docs/Imagens/Captura%20de%20tela%202026-12-15%20084452.png)

## 8. Testes e Validação

Como as etapas de desenvolvimento da PCB, implementação do firmware, integração dos componentes e testes/validação ainda constam como pendentes no status do projeto, os procedimentos planejados para esta fase são:

- **Testes Individuais:** Verificação isolada de cada subsistema — alimentação e capacitores de desacoplamento, leitura I²C dos sensores, escrita no display OLED SSD1306, acionamento dos LEDs e do buzzer via BC337, leitura dos botões com debounce e validação matemática do cálculo inteiro do Índice de Calor.
- **Testes de Integração:** Validação do ciclo completo de 15 s na partida, atualização periódica a cada 2 s, transição entre as 5 telas do OLED, comportamento do silenciamento do botão 1 ao mudar de faixa de calor, reinicialização via clique longo de 5 s ou mais no botão 2 e detecção/recuperação de falhas nos sensores.
- **Resultados Obtidos:** Pendente de execução em bancada.
- **Depuração:** Uso de OpenOCD e GDB (`gdb-multiarch`) via interface SWD (PA13 / PA14) no STM32F411.
- **Problemas Encontrados e Correções:** A registrar durante os testes de hardware e firmware (inclui a uniformização das fronteiras de faixa térmica entre 31,9 °C e 32 °C e a definição definitiva da ferramenta de CAD eletrônico).

## 9. Ferramentas de Desenvolvimento

- **Ambiente:** Ubuntu (WSL) integrado ao Visual Studio Code.
- **Compilador:** ARM GCC (`arm-none-eabi-gcc`) para compilação bare-metal/embarcada para o STM32F411.
- **Make:** GNU Make para automação do build via `firmware/Makefile`.
- **GDB / OpenOCD:** GDB (`gdb-multiarch`) e OpenOCD para gravação e depuração no alvo.
- **Git / GitHub:** Controle de versão e hospedagem do repositório `estacao-monitoramento-ambiental`.
- **Ferramentas de Projeto Eletrônico:** Ferramenta de esquemático e PCB a definir / em uso em `hardware/` (com apoio de assistentes de IA como Claude, ChatGPT e DeepSeek durante o desenvolvimento).

## 10. Resultados e Estado Final

### Funcionalidades Concluídas

- [x] Criação do repositório no GitHub.
- [x] Configuração inicial do ambiente Ubuntu.
- [x] Organização inicial da estrutura de pastas.
- [x] Desenvolvimento do esquemático eletrônico.

### Limitações

- [ ] O desenvolvimento da PCB, a implementação do firmware, a integração física dos componentes, os testes de validação e a documentação final ainda não foram concluídos.
- A ferramenta definitiva de CAD para esquemático e PCB ainda consta como "A decidir" no rascunho.

### Melhorias Futuras

- Concluir o layout e a fabricação/montagem da PCB, o firmware modular e a integração completa do sistema.
- Registrar medições de bancada, curvas de resposta e eventuais calibrações/correções encontradas nos testes.
- Avaliar recursos adicionais como registro de histórico de medições ou calibração fina de limiares ambientais conforme a aplicação final.

### Conclusão

O projeto possui arquitetura de hardware e firmware bem delineada para monitorar temperatura, umidade relativa e pressão atmosférica com cálculo do Índice de Calor e alertas multimodais (visual, textual e sonoro). Com o esquemático e a estrutura do repositório já iniciados, o foco das próximas etapas é concluir a PCB, implementar e testar o firmware no STM32F411 e validar o funcionamento integrado em bancada.

## 11. Referências Técnicas

- **Datasheets:**
  - Microcontrolador STM32F411xC / STM32F411xE (STMicroelectronics).
  - Sensor de temperatura e umidade AHT20 e sensor de pressão/temperatura BMP280 (Bosch Sensortec / fabricante do módulo).
  - Controlador de display OLED SSD1306 (Solomon Systech).
  - Transistor NPN BC337.
- **Reference Manual:** STM32F411xC/xE Advanced Arm-based 32-bit MCU Reference Manual (ST microelectronics, e.g., RM0383).
- **Programming Manual:** STM32F4 Series Cortex-M4 Programming Manual (ST microelectronics, e.g., PM0214).
- **Referências das Equações:** Formulação do Heat Index da NOAA / National Weather Service e regressão polinomial de Rothfusz (incluindo condições de aplicação e ajustes de faixa).
