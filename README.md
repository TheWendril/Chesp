# CHESP

### Chess on ESP32-S2 Mini

Um jogo de **xadrez completo rodando em um microcontrolador ESP32-S2 Mini**.

O **CHESP** nasceu da ideia de levar um jogo tradicional como o xadrez para um ambiente extremamente limitado em recursos, transformando um pequeno microcontrolador em uma máquina de xadrez independente.

> **No PC. No celular. Apenas um ESP32-S2 Mini e xadrez.**

---

## Sobre o projeto

O **CHESP** é uma implementação de xadrez desenvolvida para o **ESP32-S2 Mini**, com foco em:

* Representação completa do tabuleiro
* Regras e movimentação das peças
* Detecção de xeque e xeque-mate
* Controle de turnos
* Estrutura preparada para implementação de IA
* Execução diretamente no microcontrolador
* Baixo consumo de memória
* Funcionamento independente de computador após o firmware ser gravado

O objetivo do projeto é explorar até onde é possível levar um jogo relativamente complexo utilizando os recursos de um microcontrolador de baixo custo.

---

## Hardware

O projeto utiliza como plataforma principal:

| Componente | Descrição                                |
| ---------- | ---------------------------------------- |
| MCU        | ESP32-S2                                 |
| CPU        | Xtensa LX7                               |
| Memória    | SRAM interna do ESP32-S2                 |
| Interface  | USB                                      |
| Controle   | Conforme o hardware de entrada utilizado |
| Jogo       | Chess / Xadrez                           |

### ESP32-S2 Mini

O CHESP foi projetado pensando especificamente no **ESP32-S2 Mini**, aproveitando seus recursos computacionais e periféricos enquanto mantém o projeto pequeno e acessível.

---

## Tecnologias

O projeto é baseado principalmente em:

* C/C++
* ESP32-S2
* ESP-IDF / Arduino, conforme a implementação
* Estruturas de dados compactas, Bitboards e Masks
* Algoritmos de busca
* Sistemas embarcados

---

## Compilação

Clone o projeto:

```bash
git clone https://github.com/<seu-usuario>/chesp.git
cd chesp
```

Configure o ambiente do ESP32:

```bash
idf.py set-target esp32s2
```

Compile:

```bash
idf.py build
```

Grave o firmware:

```bash
idf.py flash
```

E monitore a saída serial:

```bash
idf.py monitor
```

Ou execute tudo de uma vez:

```bash
idf.py build flash monitor
```

> Os comandos podem variar dependendo da plataforma utilizada para o build.


de dados podem ser adaptados para ambientes com recursos limitados.

> **Complexidade não desaparece quando o hardware é pequeno.
> Ela precisa ser bem projetada.**

---

## Contribuindo

Contribuições são bem-vindas.

Se você quiser contribuir:

```bash
git clone https://github.com/<seu-usuario>/chesp.git
cd chesp
git checkout -b feature/minha-feature
```

Faça suas alterações, teste no ESP32-S2 e envie um Pull Request.

Sugestões, correções, otimizações e novas funcionalidades são bem-vindas.

---

## Licença

Este projeto está disponível sob a licença GNU/GPL 3.0.

---
