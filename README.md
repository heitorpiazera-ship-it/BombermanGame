# Bomberman — Duelo em tempo real

Projeto da disciplina de Algoritmos e Programação II, desenvolvido em C++ para o console do Windows. O jogo permite que dois jogadores disputem uma partida no mesmo teclado, com movimentação simultânea, arenas carregadas de arquivos e histórico de resultados.

## Compilação e execução

É necessário um compilador C++17 para Windows, como o MinGW. Na pasta do projeto, compile com:

```bash
g++ -std=c++17 Bomberman_corrigido.cpp -o Bomberman.exe
```

Execute `Bomberman.exe` na mesma pasta dos arquivos de mapas. Os mapas devem ser nomeados sequencialmente (`mapa1.txt`, `mapa2.txt`, etc.). O arquivo `historico.csv` é utilizado para armazenar os resultados.

## Como jogar

| Ação | Jogador 1 | Jogador 2 |
|---|---|---|
| Movimentação | W, A, S, D | Setas |
| Colocar bomba | F | Enter |
| Pausar ou continuar | P | P |
| Abandonar | Esc | Esc |

A partida possui até três rodadas e termina antecipadamente quando um jogador conquista duas vitórias. Cada rodada dura até dois minutos. O menu permite jogar, consultar o histórico, visualizar os controles e sair.

## Mapas

O cabeçalho de cada arquivo contém o número de linhas, o número de colunas e o formato (`C` ou `N`). A segunda linha contém o título da arena. As linhas seguintes representam as células.

| Elemento | Formato C | Formato N |
|---|---|---|
| Espaço livre | `.` | `0` |
| Parede | `#` | `1` |
| Bloco destrutível | `+` | `2` |
| Posição inicial do jogador 1 | `1` | `3` |
| Posição inicial do jogador 2 | `2` | `4` |

Os dois formatos são convertidos para caracteres durante a leitura. A função template `lerCelulas` permite utilizar a mesma lógica para ambos. Durante a partida, `B` representa uma bomba e `*` representa uma chama.

## Controle de tempo e teclado

| Constante | Valor |
|---|---:|
| CICLO | 33 ms |
| PASSO | 150 ms |
| PAVIO | 3000 ms |
| CHAMA | 500 ms |
| RODADA | 120000 ms |
| LIMITE | 3 bombas por jogador |
| ALCANCE | 2 células |

A biblioteca `chrono`, por meio de `steady_clock`, permite medir intervalos em milissegundos. O relógio do jogo acumula o tempo apenas enquanto a partida não está pausada. `Sleep` é utilizado para completar o intervalo do ciclo quando necessário.

A leitura do teclado utiliza `GetAsyncKeyState`, permitindo consultar várias teclas sem interromper o jogo. `FlushConsoleInputBuffer` descarta entradas acumuladas durante a partida, evitando que interfiram nas opções do menu e na confirmação de abandono. A arena é redesenhada com o reposicionamento do cursor do console.

## Decisões de projeto das structs

### Mapa

- `linhas` e `colunas` (`int`): dimensões utilizadas na alocação e no acesso às células.
- `titulo` (`string`): identificação da arena.
- `celulas` (`char**`): matriz dinâmica que representa o terreno.
- `linhaJogador` e `colunaJogador` (`int[2]`): posições iniciais dos jogadores.

As posições atuais ficam na struct `Jogador`. Separar os jogadores do terreno evita modificar a matriz a cada movimento. Uma alternativa seria manter os jogadores diretamente na matriz, misturando elementos móveis e fixos.

### Jogador

- `nome` (`string`): identificação do jogador.
- `linha` e `coluna` (`int`): posição atual.
- `vitorias` e `bombasAtivas` (`int`): contadores individuais.
- `vivo` (`bool`): indica se continua na rodada.
- `proximoMovimento` (`long long`): instante, em milissegundos, em que poderá voltar a se movimentar.

A quantidade de bombas disponíveis é calculada a partir do limite e das bombas ativas. Uma alternativa seria percorrer o vetor de bombas sempre que essa informação fosse necessária.

### Bomba

- `linha` e `coluna` (`int`): posição na arena.
- `dono` (`int`): índice do jogador proprietário.
- `alcance` (`int`): alcance no mapa.
- `inicio` (`long long`): instante de colocação.
- `marcadaParaRemocao` (`bool`): identifica elementos já processados e que serão removidos.

O tempo restante é calculado a partir do relógio do jogo. Utilizar o índice do proprietário é uma alternativa mais simples do que armazenar um ponteiro para o jogador.

### Chama

- `linha` e `coluna` (`int`): posição na arena.
- `fim` (`long long`): instante em que deixa de existir.

Não é necessário armazenar o proprietário. Uma alternativa seria manter uma matriz adicional de tempos, mas o vetor dinâmico armazena somente as células necessárias.

### Jogo

- `mapa` (`Mapa`) e `jogadores` (`Jogador[2]`): arena e participantes.
- `bombas` (`Bomba*`) e `chamas` (`Chama*`): vetores dinâmicos.
- `quantidadeBombas`, `capacidadeBombas`, `quantidadeChamas` e `capacidadeChamas` (`int`): controle dos vetores.
- `rodada` (`int`): número da rodada atual.
- `tempo` (`long long`): relógio lógico da partida.
- `pausado` (`bool`): estado da pausa.

A estrutura reúne o estado da partida e evita variáveis globais mutáveis. Uma alternativa seria passar cada informação separadamente às funções, aumentando a quantidade de parâmetros.

### Registro

- `nomeJogador1` e `nomeJogador2` (`string`): identificação dos participantes.
- `mapa` (`int`): identificador da arena.
- `vitoriasJogador1` e `vitoriasJogador2` (`int`): resultado.
- `segundos` (`int`): duração acumulada da partida em segundos.

Armazena somente as informações necessárias ao histórico, sem guardar todo o estado do jogo. Uma alternativa seria trabalhar diretamente com linhas de texto do CSV, dificultando o acesso aos campos individuais.

### Acoes

- `dl` e `dc` (`int[2]`): deslocamentos dos jogadores.
- `bomba` (`bool[2]`), `pausa` e `sair` (`bool`): ações identificadas na leitura do teclado.

Separa a leitura das teclas da aplicação das regras. Uma alternativa seria modificar o jogo diretamente dentro da função de leitura.

## Alocação dinâmica e templates

A matriz do mapa é criada por `alocarMapa` e liberada por `liberarMapa`. Os vetores de bombas e chamas começam com capacidade 2, são criados em `iniciarRodada` e liberados em `encerrarRodada`.

A função template `crescer` dobra a capacidade do vetor, copia os elementos e libera a alocação anterior. A função template `remover` desloca os elementos seguintes e reduz a quantidade utilizada, mantendo a capacidade. Ambas utilizam `typename` para trabalhar com tipos diferentes sem duplicar código.

O histórico também utiliza um vetor dinâmico de registros, liberado após sua exibição. A lista de mapas válidos é alocada durante a seleção da arena e liberada antes do início da partida.

## Histórico

As partidas finalizadas são registradas em `historico.csv`, contendo os nomes dos jogadores, o identificador do mapa, as vitórias de cada participante e a duração em segundos. A opção Histórico apresenta o total de registros e até as dez partidas mais recentes.
