# Bomberman — implementação de referência para estudo

## Compilação
Windows, MinGW com C++17: `g++ -std=c++17 Bomberman.cpp -o Bomberman.exe`.
Execute na pasta dos mapas: `Bomberman.exe`. Preencha equipe e professor na opção Sobre. Os três mapas propostos precisam de aprovação do professor. Confirme as regras de autoria e uso de IA antes da entrega.

## Intervalos
CICLO 33 ms; PASSO 150 ms; PAVIO 3000 ms; CHAMA 500 ms; RODADA 120000 ms.
O relógio steady_clock mede diferenças em milissegundos. O relógio lógico do jogo só acumula diferenças quando não pausado. Sleep apenas completa o ciclo.

## Decisões de projeto das structs
- Mapa: linhas/colunas int dimensionam char** cel (matriz dinâmica); titulo string identifica o arquivo; lin e col guardam as posições iniciais dos dois jogadores, separadas das posições atuais. Alternativa: manter símbolos de jogadores na matriz, o que misturaria terreno e entidades móveis.
- Jogador: nome string, lin/col int, vitorias e ativas int, vivo bool, proximo long long (instante do próximo passo). Bombas disponíveis são calculadas, não armazenadas. Alternativa: contar as bombas do jogador sempre que necessário.
- Bomba: lin/col int, dono int (índice do jogador, não ponteiro), alcance int, inicio long long, marcada bool (evita processamento duplicado). Não guarda pavio restante, calculado por diferença. Alternativa: ponteiro para jogador ou contagem regressiva atualizada a cada ciclo.
- Chama: lin/col int, fim long long. Não precisa guardar proprietário. Alternativa: matriz de tempos por célula.
- Jogo: mapa, dois jogadores, ponteiros para vetores de bombas/chamas, respectivas quantidades e capacidades int, rodada int, tempo long long e pausado bool. Centraliza o estado sem variáveis globais mutáveis. Alternativa: repassar todos os dados individualmente.
- Registro: nomes string; mapa, vitórias e segundos int, para representar uma linha CSV. Não guarda o mapa inteiro. Alternativa: guardar linhas brutas sem campos estruturados.
- Acoes: deslocamentos int e estados de teclas bool, separa leitura de teclado da aplicação das regras.

## Alocação dinâmica
alocarMapa cria vetor de ponteiros e cada linha; liberarMapa libera linhas e vetor externo, inclusive em caso de validação inválida. iniciarRodada cria vetores de Bomba e Chama, capacidade 2; encerrarRodada os libera junto com o mapa, inclusive no abandono. crescer cria novo vetor, copia e libera antigo; remover desloca elementos sem reduzir capacidade. jogar aloca e libera a lista de mapas válidos. carregarHistorico aloca o vetor exato; mostrarHistorico libera. Nenhum ponteiro para elemento é mantido durante crescimento.

## Formatos
lerCelulas<T> usa char ou int e traduz ambos para char. As posições iniciais são armazenadas separadamente. Validação de dimensões, símbolos, quantidade por linha e jogadores. O mapa é recarregado a cada rodada, evitando manter duas cópias; depende de o arquivo permanecer disponível.

## Extras
Nenhum.

## Limitações e testes
Núcleo compilado em Linux; execução interativa e APIs de console/teclado do Windows não foram verificadas neste ambiente. Mapas autorais são propostas não aprovadas. Não foi possível garantir a equivalência de estilo com o repositório anterior. Esta é uma referência gerada com assistência de IA, não uma comprovação de autoria individual.
