#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <iomanip>

#include <windows.h>

using namespace std;
using namespace chrono;

const int CICLO = 33, PASSO = 150, PAVIO = 3000, CHAMA = 500, RODADA = 120000, LIMITE = 3, ALCANCE = 2;

struct Mapa
{
    int linhas = 0;
    int colunas = 0;
    string titulo;
    char **celulas = nullptr;
    int linhaJogador[2] = {};
    int colunaJogador[2] = {};
};

struct Jogador
{
    string nome;
    int linha = 0;
    int coluna = 0;
    int vitorias = 0;
    int bombasAtivas = 0;
    bool vivo = true;
    long long proximoMovimento = 0;
};

struct Bomba
{
    int linha;
    int coluna;
    int dono;
    int alcance;
    long long inicio;
    bool marcadaParaRemocao;
};

struct Chama
{
    int linha;
    int coluna;
    long long fim;
};

struct Jogo
{
    Mapa mapa;
    Jogador jogadores[2];
    Bomba *bombas = nullptr;
    Chama *chamas = nullptr;
    int quantidadeBombas = 0;
    int capacidadeBombas = 2;
    int quantidadeChamas = 0;
    int capacidadeChamas = 2;
    int rodada = 1;
    long long tempo = 0;
    bool pausado = false;
};

struct Registro
{
    string nomeJogador1;
    string nomeJogador2;
    int mapa = 0;
    int vitoriasJogador1 = 0;
    int vitoriasJogador2 = 0;
    int segundos = 0;
};

long long agora()
{
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

template<typename T>
void crescer(T *&v, int n, int &cap)
{
    T *novo = new T[cap * 2];
    for (int i = 0; i < n; i++)
        novo[i] = v[i];
    delete[] v;
    v = novo;
    cap *= 2;
}

template<typename T>
void remover(T *v, int &n, int i)
{
    for (int j = i; j < n - 1; j++)
        v[j] = v[j + 1];
    n--;
}

void liberarMapa(Mapa &m)
{
    if (m.celulas)
    {
        for (int i = 0; i < m.linhas; i++)
            delete[] m.celulas[i];
        delete[] m.celulas;
    }
    m.celulas = nullptr;
}

void alocarMapa(Mapa &m)
{
    m.celulas = new char *[m.linhas];
    for (int i = 0; i < m.linhas; i++)
        m.celulas[i] = new char[m.colunas];
}

char traduzir(char x)
{
    if (string("#+.12").find(x) != string::npos)
        return x;
    return '?';
}

char traduzir(int x)
{
    if (x >= 0 && x <= 4)
        return ".#+12"[x];
    return '?';
}

template<typename T>
bool lerCelulas(ifstream &arq, Mapa &m, string &erro)
{
    int cont[2] = {};
    string linha;
    for (int i = 0; i < m.linhas; i++)
    {
        if (!getline(arq, linha))
        {
            erro = "faltam linhas";
            return false;
        }
        istringstream s(linha);
        for (int j = 0; j < m.colunas; j++)
        {
            T x;
            if (!(s >> x))
            {
                erro = "faltam valores na linha";
                return false;
            }
            char c = traduzir(x);
            if (c == '?')
            {
                erro = "valor invalido";
                return false;
            }
            if (c == '1' || c == '2')
            {
                int k = c - '1';
                cont[k]++;
                m.linhaJogador[k] = i;
                m.colunaJogador[k] = j;
                c = '.';
            }
            m.celulas[i][j] = c;
        }
        s >> ws;
        if (!s.eof())
        {
            erro = "conteudo extra";
            return false;
        }
    }
    if (cont[0] != 1 || cont[1] != 1)
    {
        erro = "deve haver um jogador de cada";
        return false;
    }
    return true;
}

bool carregarMapa(int id, Mapa &m, string &erro)
{
    ifstream arq("mapa" + to_string(id) + ".txt");
    char formato;
    string resto;
    if (!arq)
    {
        erro = "arquivo ausente";
        return false;
    }
    if (!(arq >> m.linhas >> m.colunas >> formato) || m.linhas < 5 || m.colunas < 5 || (formato != 'C' && formato != 'N'))
    {
        erro = "cabecalho invalido";
        return false;
    }
    getline(arq, resto);
    if (resto.find_first_not_of(" \t\r") != string::npos)
    {
        erro = "cabecalho invalido";
        return false;
    }
    if (!getline(arq, m.titulo) || m.titulo.empty())
    {
        erro = "titulo ausente";
        return false;
    }
    alocarMapa(m);
    bool ok;
    if (formato == 'C')
        ok = lerCelulas<char>(arq, m, erro);
    else
        ok = lerCelulas<int>(arq, m, erro);
    if (!ok)
        liberarMapa(m);
    return ok;
}

int contarMapas()
{
    int n = 0;
    while (true)
    {
        ifstream a("mapa" + to_string(n + 1) + ".txt");
        if (!a)
            return n;
        n++;
    }
}

bool dentro(const Mapa &m, int l, int c)
{
    return l >= 0 && c >= 0 && l < m.linhas && c < m.colunas;
}

int buscaBomba(const Jogo &j, int l, int c)
{
    for (int i = 0; i < j.quantidadeBombas; i++)
    {
        if (j.bombas[i].linha == l && j.bombas[i].coluna == c)
            return i;
    }
    return -1;
}

void mover(Jogo &j, int k, int dl, int dc)
{
    Jogador &p = j.jogadores[k];
    int l = p.linha + dl;
    int c = p.coluna + dc;
    Jogador &outro = j.jogadores[1 - k];

    if (!p.vivo || j.tempo < p.proximoMovimento || !dentro(j.mapa, l, c) || j.mapa.celulas[l][c] != '.' || buscaBomba(j, l, c) >= 0 || (outro.vivo && outro.linha == l && outro.coluna == c))
        return;

    p.linha = l;
    p.coluna = c;
    p.proximoMovimento = j.tempo + PASSO;
}

void colocar(Jogo &j, int k)
{
    Jogador &p = j.jogadores[k];
    if (!p.vivo || p.bombasAtivas >= LIMITE || buscaBomba(j, p.linha, p.coluna) >= 0)
        return;
    if (j.quantidadeBombas == j.capacidadeBombas)
        crescer(j.bombas, j.quantidadeBombas, j.capacidadeBombas);
    j.bombas[j.quantidadeBombas++] = {p.linha, p.coluna, k, ALCANCE, j.tempo, false};
    p.bombasAtivas++;
}

void adicionarChama(Jogo &j, int l, int c)
{
    for (int i = 0; i < j.quantidadeChamas; i++)
    {
        if (j.chamas[i].linha == l && j.chamas[i].coluna == c)
        {
            j.chamas[i].fim = j.tempo + CHAMA;
            return;
        }
    }
    if (j.quantidadeChamas == j.capacidadeChamas)
        crescer(j.chamas, j.quantidadeChamas, j.capacidadeChamas);
    j.chamas[j.quantidadeChamas++] = {l, c, j.tempo + CHAMA};
}

void explodir(Jogo &j, int i)
{
    if (j.bombas[i].marcadaParaRemocao)
        return;
    j.bombas[i].marcadaParaRemocao = true;
    Bomba b = j.bombas[i];
    adicionarChama(j, b.linha, b.coluna);
    int dl[] = {-1, 1, 0, 0};
    int dc[] = {0, 0, -1, 1};
    for (int d = 0; d < 4; d++)
    {
        for (int a = 1; a <= b.alcance; a++)
        {
            int l = b.linha + dl[d] * a;
            int c = b.coluna + dc[d] * a;
            if (!dentro(j.mapa, l, c) || j.mapa.celulas[l][c] == '#')
                break;
            adicionarChama(j, l, c);
            if (j.mapa.celulas[l][c] == '+')
            {
                j.mapa.celulas[l][c] = '.';
                break;
            }
            int k = buscaBomba(j, l, c);
            if (k >= 0)
                explodir(j, k);
        }
    }
}

void atualizarBombas(Jogo &j)
{
    for (int i = 0; i < j.quantidadeBombas; i++)
    {
        if (j.tempo - j.bombas[i].inicio >= PAVIO)
            explodir(j, i);
    }
    for (int i = j.quantidadeBombas - 1; i >= 0; i--)
    {
        if (j.bombas[i].marcadaParaRemocao)
        {
            j.jogadores[j.bombas[i].dono].bombasAtivas--;
            remover(j.bombas, j.quantidadeBombas, i);
        }
    }
}

void atualizarChamas(Jogo &j)
{
    for (int i = j.quantidadeChamas - 1; i >= 0; i--)
    {
        if (j.tempo >= j.chamas[i].fim)
            remover(j.chamas, j.quantidadeChamas, i);
    }
}

void verificarJogadores(Jogo &j)
{
    for (int k = 0; k < 2; k++)
    {
        for (int i = 0; i < j.quantidadeChamas; i++)
        {
            if (j.jogadores[k].linha == j.chamas[i].linha && j.jogadores[k].coluna == j.chamas[i].coluna)
                j.jogadores[k].vivo = false;
        }
    }
}

void atualizarRelogio(Jogo *j, long long &anterior)
{
    long long atual = agora();
    if (!j->pausado)
        j->tempo += atual - anterior;
    anterior = atual;
}

void iniciarRodada(Jogo &j)
{
    j.quantidadeBombas = j.quantidadeChamas = 0;
    j.capacidadeBombas = j.capacidadeChamas = 2;
    j.bombas = new Bomba[2];
    j.chamas = new Chama[2];
    j.tempo = 0;
    j.pausado = false;
    for (int k = 0; k < 2; k++)
    {
        Jogador &p = j.jogadores[k];
        p.linha = j.mapa.linhaJogador[k];
        p.coluna = j.mapa.colunaJogador[k];
        p.vivo = true;
        p.bombasAtivas = 0;
        p.proximoMovimento = 0;
    }
}

void encerrarRodada(Jogo &j)
{
    delete[] j.bombas;
    delete[] j.chamas;
    j.bombas = nullptr;
    j.chamas = nullptr;
    liberarMapa(j.mapa);
}

bool fimRodada(const Jogo &j)
{
    return j.tempo >= RODADA || !j.jogadores[0].vivo || !j.jogadores[1].vivo;
}

void desenhar(const Jogo &j)
{
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), COORD{0, 0});
    ostringstream s;
    int t = (int)((RODADA - j.tempo + 999) / 1000);
    if (t < 0)
        t = 0;
    s << "Rodada " << j.rodada << "  Tempo " << setfill('0') << setw(2) << t / 60 << ":" << setw(2) << t % 60 << setfill(' ') << "      \n";
    for (int k = 0; k < 2; k++)
    {
        s << j.jogadores[k].nome << " Vitorias: " << j.jogadores[k].vitorias << " Disponiveis: " << LIMITE - j.jogadores[k].bombasAtivas << "    \n";
    }
    for (int l = 0; l < j.mapa.linhas; l++)
    {
        for (int c = 0; c < j.mapa.colunas; c++)
        {
            char x = j.mapa.celulas[l][c];
            if (buscaBomba(j, l, c) >= 0)
                x = 'B';
            for (int i = 0; i < j.quantidadeChamas; i++)
            {
                if (j.chamas[i].linha == l && j.chamas[i].coluna == c)
                    x = '*';
            }
            for (int k = 0; k < 2; k++)
            {
                if (j.jogadores[k].vivo && j.jogadores[k].linha == l && j.jogadores[k].coluna == c)
                    x = '1' + k;
            }
            s << x;
        }
        s << '\n';
    }
    if (j.pausado)
        s << "PAUSADO - P para continuar";
    else
        s << "P: pausa | ESC: abandonar";
    s << "             \n";
    cout << s.str() << flush;
}

void gravar(const Registro &r)
{
    ofstream a("historico.csv", ios::app);
    a << r.nomeJogador1 << ',' << r.nomeJogador2 << ',' << r.mapa << ',' << r.vitoriasJogador1 << ',' << r.vitoriasJogador2 << ',' << r.segundos << '\n';
}

Registro *carregarHistorico(int &n)
{
    ifstream a("historico.csv");
    string l;
    n = 0;
    while (getline(a, l))
        n++;
    if (!n)
        return nullptr;
    a.clear();
    a.seekg(0);
    Registro *v = new Registro[n];
    int i = 0;
    while (getline(a, l))
    {
        istringstream s(l);
        char virg;
        getline(s, v[i].nomeJogador1, ',');
        getline(s, v[i].nomeJogador2, ',');
        s >> v[i].mapa >> virg >> v[i].vitoriasJogador1 >> virg >> v[i].vitoriasJogador2 >> virg >> v[i].segundos;
        i++;
    }
    return v;
}

void mostrarHistorico()
{
    int n;
    Registro *v = carregarHistorico(n);
    cout << "Total: " << n << '\n';
    for (int i = n - 1; i >= 0 && i >= n - 10; i--)
    {
        cout << v[i].nomeJogador1 << " x " << v[i].nomeJogador2 << " | mapa " << v[i].mapa << " | " << v[i].vitoriasJogador1 << ":" << v[i].vitoriasJogador2 << " | " << v[i].segundos << "s\n";
    }
    delete[] v;
}


bool tecla(int k)
{
    return (GetAsyncKeyState(k) & 0x8000) != 0;
}

void limparTeclado()
{
    FlushConsoleInputBuffer(GetStdHandle(STD_INPUT_HANDLE));
}

struct Acoes
{
    int dl[2] = {};
    int dc[2] = {};
    bool bomba[2] = {};
    bool pausa = false;
    bool sair = false;
};

Acoes lerTeclado()
{
    Acoes a;
    int teclas[2][4] = {
        {'W', 'S', 'A', 'D'},
        {VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT}
    };
    for (int k = 0; k < 2; k++)
    {
        if (tecla(teclas[k][0]))
            a.dl[k] = -1;
        else if (tecla(teclas[k][1]))
            a.dl[k] = 1;
        else if (tecla(teclas[k][2]))
            a.dc[k] = -1;
        else if (tecla(teclas[k][3]))
            a.dc[k] = 1;
    }
    a.bomba[0] = tecla('F');
    a.bomba[1] = tecla(VK_RETURN);
    a.pausa = tecla('P');
    a.sair = tecla(VK_ESCAPE);
    return a;
}

bool executarRodada(Jogo &j)
{
    long long anterior = agora();
    bool pAnt = false;
    bool eAnt = false;
    bool bAnt[2] = {true, true};
    system("cls");
    while (!fimRodada(j))
    {
        long long inicio = agora();
        atualizarRelogio(&j, anterior);
        Acoes a = lerTeclado();
        if (a.pausa && !pAnt)
            j.pausado = !j.pausado;
        if (a.sair && !eAnt)
        {
            limparTeclado();
            cout << "\nAbandonar? (s/n): ";
            string resp;
            getline(cin, resp);
            anterior = agora();
            if (resp == "s" || resp == "S")
                return false;
            system("cls");
        }
        if (!j.pausado)
        {
            atualizarChamas(j);
            atualizarBombas(j);
            verificarJogadores(j);
            if (!fimRodada(j))
            {
                for (int k = 0; k < 2; k++)
                {
                    if (a.dl[k] || a.dc[k])
                        mover(j, k, a.dl[k], a.dc[k]);
                    if (a.bomba[k] && !bAnt[k])
                        colocar(j, k);
                }
                verificarJogadores(j);
            }
        }
        pAnt = a.pausa;
        eAnt = a.sair;
        for (int k = 0; k < 2; k++)
            bAnt[k] = a.bomba[k];
        desenhar(j);
        long long falta = CICLO - (agora() - inicio);
        if (falta > 0)
            Sleep((DWORD)falta);
    }
    return true;
}


void jogar()
{
    int n = contarMapas();
    if (!n)
    {
        cout << "Sem mapas\n";
        return;
    }
    int *validos = new int[n];
    int q = 0;
    for (int i = 1; i <= n; i++)
    {
        Mapa m;
        string erro;
        bool ok = carregarMapa(i, m, erro);
        cout << i << " - ";
        if (ok)
            cout << m.titulo;
        else
            cout << "Indisponivel: " << erro;
        cout << '\n';
        if (ok)
            validos[q++] = i;
        liberarMapa(m);
    }
    if (!q)
    {
        delete[] validos;
        return;
    }
    cout << "0 - Aleatorio\nEscolha: ";
    string linha;
    getline(cin, linha);
    istringstream s(linha);
    int id;
    if (!(s >> id))
    {
        delete[] validos;
        return;
    }
    if (id == 0)
        id = validos[rand() % q];
    bool valido = false;
    for (int i = 0; i < q; i++)
    {
        if (validos[i] == id)
            valido = true;
    }
    delete[] validos;
    if (!valido)
        return;
    Jogo j;
    for (int k = 0; k < 2; k++)
    {
        do
        {
            cout << "Nome jogador " << k + 1 << ": ";
            getline(cin, j.jogadores[k].nome);
        }
        while (cin && (j.jogadores[k].nome.empty() || j.jogadores[k].nome.size() > 10 || j.jogadores[k].nome.find_first_of(" ,\t") != string::npos));
        if (!cin)
            return;
    }
    long long total = 0;
    for (j.rodada = 1; j.rodada <= 3; j.rodada++)
    {
        string erro;
        if (!carregarMapa(id, j.mapa, erro))
        {
            cout << erro << '\n';
            return;
        }
        iniciarRodada(j);
        bool terminou = executarRodada(j);
        limparTeclado();
        total += j.tempo;
        if (terminou && j.tempo < RODADA && j.jogadores[0].vivo != j.jogadores[1].vivo)
        {
            int vencedor;
            if (j.jogadores[0].vivo)
                vencedor = 0;
            else
                vencedor = 1;
            j.jogadores[vencedor].vitorias++;
        }
        encerrarRodada(j);
        if (!terminou)
            return;
        if (j.jogadores[0].vitorias == 2 || j.jogadores[1].vitorias == 2)
            break;
    }
    Registro r{
        j.jogadores[0].nome,
        j.jogadores[1].nome,
        id,
        j.jogadores[0].vitorias,
        j.jogadores[1].vitorias,
        (int)(total / 1000)
    };
    gravar(r);
    cout << "\nResultado: " << r.vitoriasJogador1 << " x " << r.vitoriasJogador2 << '\n';

}

int main()
{
    srand((unsigned)time(nullptr));
    string op;
    while (true)
    {
        cout << "\n1 Jogar\n"
             << "2 Historico\n"
             << "3 Como jogar\n"
             << "4 Sobre\n"
             << "5 Fim\n";
        if (!getline(cin, op) || op == "5")
            break;
        if (op == "1")
        {
            jogar();
            limparTeclado();
        }
        else if (op == "2")
            mostrarHistorico();
        else if (op == "3")
        {
            cout << "WASD para mover o jogador 1 e F para bombas,  P pausa o jogo, ESC sai da partida. Melhor de 3\n";
            cout << "SETINHAS para mover o jogador 2 e ENTER para bombas,  P pausa o jogo, ESC sai da partida. Melhor de 3\n";
        }
        else if (op == "4")
        {
            cout << "Jogo estilo Bomberman desenvolvido na disciplina deAlgoritmos e Programacao II\n"
                 << "Desenvolvido por Heitor Becker Piazera\n";
        }
    }
    return 0;
}
