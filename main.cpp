#include <iostream>
#include <windows.h>
#include <conio.h>
#include <ctime>
#include <cmath>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <algorithm>
#include <mmsystem.h>

#include "resources/mapas.h"

#define TAM 15
#define quantidadeFases 4
#define quantidadeDificuldades 3

using namespace std;

// --- VARIÁVEIS GLOBAIS DE PONTUAÇÃO ---
int movimentos = 0;
int bombasUsadas = 0;
int inimigosAbatidos = 0;
int caixasDestruidas = 0;
string playerName = "";

// --- ESTRUTURAS ---
struct Ranking {
    string playerName;
    int pontuacao;
    int bombas;
    int movimentos;
    int caixas;
    int tempo;
    std::string data;
};

struct Coordenadas {
    int X, Y;
};

struct Explosao {
    Coordenadas posicao;
    bool explodindo = false;
    DWORD tempoExplodindo = 0;
};

struct Bomba {
    Coordenadas posicao;
    bool bombaAtiva = false;
    DWORD tempobomba = 0;
    Explosao explosao;
};

struct Inimigo {
    Coordenadas posicao;
    int direcao = 0;
    DWORD tempoMover = 0;
    bool isBoss = false;
    DWORD tempoTeleporte = 0;
    DWORD tempoSpawnBomba = 0;
    int vidas = 1;
};

struct Personagem {
    Coordenadas posicao;
    bool hp = true;
    int vidas = 1;
    int raioBomba = 1;
    int maxBombas = 1;
    int velocidade = 1;
    bool bombaRelogio = false;
    bool invulneravel = false;
    bool fantasma = false;
};

// --- MAPAS DO JOGO ---
int mapasDificuldade[quantidadeDificuldades][quantidadeFases][TAM][TAM];

// --- PROTÓTIPOS DAS FUNÇÕES ---
void posicionarPortal(int mapaAtual[TAM][TAM]);
bool iniciarJogo(int dificuldade, int fase);
void exibirRanking();
void exibirSistemaPontuacao();
void exibirDificuldadesEItens();
void exibirComoFunciona();
void pausarParaVoltar();
void exibirMenuPrincipal();
bool compararPontuacao(const Ranking &a, const Ranking &b);
void moverCursorParaInicio();
void limparTela();
void exibirTelaVitoria();
void exibirTelaDerrota();
bool verificarVitoria(Inimigo inimigos[], int qtd);
void limparExplosao(int mapaAtual[TAM][TAM]);
void desenharExplosao(int mapaAtual[TAM][TAM], int fogoX, int fogoY, Personagem &p, Inimigo inimigos[], int qtd);
void gerenciarBomba(int mapaAtual[TAM][TAM], Bomba &bomba, Personagem &personagem, Inimigo inimigos[], int quantidadeInimigos, bool &jogoAtivo);
void moverInimigo(int mapaAtual[TAM][TAM], Inimigo &ini, Bomba &b, Personagem &p, int dificuldade);
void renderizarHUD(Personagem p, int tempoDecorrido, int pontos, Inimigo inimigos[], int qtd);
void renderizarJogo(int mapaAtual[TAM][TAM], Personagem p, Inimigo inimigos[], int qtd, Bomba b, vector<Bomba> &bombasBoss);
void renderizarLinhasRanking();
void atualizarRanking(const string &playerName, int totalPontos, int tempoGasto);
void gerarCaixasAleatorias(int mapaAtual[TAM][TAM], int chanceCaixa);
bool posicaoProtegida(int linha, int coluna);
void exibirTelaFinal(int totalPontos, int tempoGasto);
int escolherDificuldade();
void acoesBoss(int mapaAtual[TAM][TAM], Inimigo &boss, Personagem &p, vector<Bomba> &bombasBoss);
void gerenciarBombasBoss(int mapaAtual[TAM][TAM], vector<Bomba> &bombasBoss, Personagem &p, Inimigo inimigos[], int qtd);

template <typename T>
T calcularPontuacaoDinamica(T abatidos, T caixas, T movs, T bombas) {
    T pontos = (abatidos * 100) + (caixas * 20) - movs - (bombas * 2);
    return pontos < 0 ? 0 : pontos;
}

void exibirMensagemStatus(string msg) {
    cout << "\n> " << msg << " <\n";
}
void exibirMensagemStatus(string msg, int delayMs) {
    cout << "\n> " << msg << " <\n";
    Sleep(delayMs);
}

bool verificaCaminho(int mapaAtual[TAM][TAM], int x, int y, Bomba &b, bool fantasma = false) {
    if (x < 0 || x >= TAM || y < 0 || y >= TAM) return false;
    if (mapaAtual[x][y] == 1) return false;
    if (!fantasma && mapaAtual[x][y] == 2) return false;
    if (b.bombaAtiva && x == b.posicao.X && y == b.posicao.Y) return false;
    return true;
}

void propagarFogoRecursivo(int mapaAtual[TAM][TAM], int x, int y, int raio, int dx, int dy) {
    if (raio == 0) return;

    int nx = x + dx;
    int ny = y + dy;

    if (nx < 0 || nx >= TAM || ny < 0 || ny >= TAM) return;
    if (mapaAtual[nx][ny] == 1) return;

    if (mapaAtual[nx][ny] == 2) {
        caixasDestruidas++;
        if (rand() % 100 < 40) {
            mapaAtual[nx][ny] = (rand() % 7) + 6;
        } else {
            mapaAtual[nx][ny] = 4;
        }
        return;
    }

    if (mapaAtual[nx][ny] != 5) mapaAtual[nx][ny] = 4;
    propagarFogoRecursivo(mapaAtual, nx, ny, raio - 1, dx, dy);
}

void limparExplosao(int mapaAtual[TAM][TAM]) {
    for(int i = 0; i < TAM; i++) {
        for(int j = 0; j < TAM; j++) {
            if(mapaAtual[i][j] == 4) mapaAtual[i][j] = 0;
        }
    }
}

void desenharExplosao(int mapaAtual[TAM][TAM], int fogoX, int fogoY, Personagem &p, Inimigo inimigos[], int qtd) {
    mapaAtual[fogoX][fogoY] = 4;

    propagarFogoRecursivo(mapaAtual, fogoX, fogoY, p.raioBomba, 1, 0);
    propagarFogoRecursivo(mapaAtual, fogoX, fogoY, p.raioBomba, -1, 0);
    propagarFogoRecursivo(mapaAtual, fogoX, fogoY, p.raioBomba, 0, 1);
    propagarFogoRecursivo(mapaAtual, fogoX, fogoY, p.raioBomba, 0, -1);

    for (int k = 0; k < qtd; k++) {
        if (inimigos[k].posicao.X != -1 && mapaAtual[inimigos[k].posicao.X][inimigos[k].posicao.Y] == 4) {
            inimigos[k].vidas--;

            if (inimigos[k].vidas <= 0) {
                inimigos[k].posicao.X = -1;
                inimigosAbatidos++;
            } else if (inimigos[k].isBoss) {
                inimigos[k].tempoTeleporte = 0;
            }
        }
    }

    if (mapaAtual[p.posicao.X][p.posicao.Y] == 4) {
        if (p.invulneravel) {
            p.invulneravel = false;
        } else {
            p.vidas--;
            if (p.vidas <= 0) p.hp = false;
        }
    }
}

void acoesBoss(int mapaAtual[TAM][TAM], Inimigo &boss, Personagem &p, vector<Bomba> &bombasBoss) {
    DWORD agora = GetTickCount();

    if (agora - boss.tempoTeleporte > 5000) {
        vector<Coordenadas> livres;
        for(int i = 0; i < TAM; i++) {
            for(int j = 0; j < TAM; j++) {
                if(mapaAtual[i][j] == 0 && (abs(i - p.posicao.X) > 2 || abs(j - p.posicao.Y) > 2)) {
                    livres.push_back({i, j});
                }
            }
        }
        if(!livres.empty()) {
            boss.posicao = livres[rand() % livres.size()];
            Beep(700, 50); // Efeito sonoro do teleporte do boss
        }
        boss.tempoTeleporte = agora;
    }

    if (agora - boss.tempoSpawnBomba > 4000) {
        Bomba bombaBoss;
        bombaBoss.posicao = p.posicao;
        bombaBoss.bombaAtiva = true;
        bombaBoss.tempobomba = agora;
        bombasBoss.push_back(bombaBoss);
        boss.tempoSpawnBomba = agora;
        Beep(500, 50); // Efeito sonoro da bomba plantada pelo Boss
    }
}

void gerenciarBombasBoss(int mapaAtual[TAM][TAM], vector<Bomba> &bombasBoss, Personagem &p, Inimigo inimigos[], int qtd) {
    DWORD agora = GetTickCount();

    for (auto it = bombasBoss.begin(); it != bombasBoss.end(); ) {
        if (it->bombaAtiva && (agora - it->tempobomba > 2000)) {
            it->bombaAtiva = false;
            it->explosao.explodindo = true;
            it->explosao.posicao = it->posicao;
            it->explosao.tempoExplodindo = agora;

            int raioOriginal = p.raioBomba;
            p.raioBomba = 3;
            desenharExplosao(mapaAtual, it->posicao.X, it->posicao.Y, p, inimigos, qtd);
            p.raioBomba = raioOriginal;

            Beep(350, 100); // Explosão do Boss
            Beep(250, 150);
        }

        if (it->explosao.explodindo) {
            if (mapaAtual[p.posicao.X][p.posicao.Y] == 4) {
                if (p.invulneravel) p.invulneravel = false;
                else {
                    p.vidas--;
                    if(p.vidas <= 0) p.hp = false;
                    p.posicao = {1,1};
                }
            }
            if (agora - it->explosao.tempoExplodindo > 500) {
                limparExplosao(mapaAtual);
                it = bombasBoss.erase(it);
                continue;
            }
        }
        ++it;
    }
}

void gerenciarBomba(int mapaAtual[TAM][TAM], Bomba &bomba, Personagem &personagem, Inimigo inimigos[], int quantidadeInimigos, bool &jogoAtivo) {
    DWORD agora = GetTickCount();

    if (bomba.bombaAtiva) {
        DWORD tempoDetonacao = personagem.bombaRelogio ? 1000 : 2500;

        if (agora - bomba.tempobomba > tempoDetonacao) {
            bomba.bombaAtiva = false;
            bomba.explosao.explodindo = true;
            bomba.explosao.posicao = bomba.posicao;
            bomba.explosao.tempoExplodindo = agora;
            desenharExplosao(mapaAtual, bomba.posicao.X, bomba.posicao.Y, personagem, inimigos, quantidadeInimigos);

            Beep(400, 100);
            Beep(300, 150);
        }
    }

    if (bomba.explosao.explodindo) {
        if (mapaAtual[personagem.posicao.X][personagem.posicao.Y] == 4) {
            if (!personagem.invulneravel) {
                personagem.vidas--;
                if(personagem.vidas <= 0) personagem.hp = false;
            } else {
                personagem.invulneravel = false;
            }
        }

        if (agora - bomba.explosao.tempoExplodindo > 500) {
            limparExplosao(mapaAtual);
            bomba.explosao.explodindo = false;
        }
    }

    if (!personagem.hp) jogoAtivo = false;
}

void moverInimigo(int mapaAtual[TAM][TAM], Inimigo &ini, Bomba &b, Personagem &p, int dificuldade) {
    if (ini.posicao.X == -1) return;

    DWORD velocidade = ini.isBoss ? 400 : 800;

    if (GetTickCount() - ini.tempoMover > velocidade) {
        int chancePerseguir = 0;
        if (ini.isBoss) chancePerseguir = 100;
        else if (dificuldade == 1) chancePerseguir = 50;
        else if (dificuldade == 2) chancePerseguir = 75;

        if (rand() % 100 < chancePerseguir) {
            if (ini.posicao.X < p.posicao.X) ini.direcao = 1;
            else if (ini.posicao.X > p.posicao.X) ini.direcao = 0;
            else if (ini.posicao.Y < p.posicao.Y) ini.direcao = 3;
            else if (ini.posicao.Y > p.posicao.Y) ini.direcao = 2;
        } else {
            if (rand() % 100 < 50) ini.direcao = rand() % 4;
        }

        int novoX = ini.posicao.X;
        int novoY = ini.posicao.Y;

        switch (ini.direcao) {
            case 0: novoX--; break;
            case 1: novoX++; break;
            case 2: novoY--; break;
            case 3: novoY++; break;
        }

        if (verificaCaminho(mapaAtual, novoX, novoY, b) && mapaAtual[novoX][novoY] != 4) {
            ini.posicao.X = novoX;
            ini.posicao.Y = novoY;
            Beep(300, 5); // Bipe ultra-curto do inimigo caminhando
        } else {
            ini.direcao = rand() % 4;
        }
        ini.tempoMover = GetTickCount();
    }
}

void posicionarPortal(int mapaAtual[TAM][TAM]) {
    vector<Coordenadas> livres;
    for (int i = 0; i < TAM; i++) {
        for (int j = 0; j < TAM; j++) {
            if (mapaAtual[i][j] == 0) livres.push_back({i, j});
        }
    }
    if (!livres.empty()) {
        Coordenadas pos = livres[rand() % livres.size()];
        mapaAtual[pos.X][pos.Y] = 5;
    }
}

bool iniciarJogo(int dificuldade, int fase) {
    bool venceuFase = false;
    int mapaAtual[TAM][TAM];
    int quantidadeInimigos;
    bool portalAtivo = false;
    Coordenadas portalPos = {-1, -1};

    for(int i = 0; i < TAM; i++) {
        for(int j = 0; j < TAM; j++) {
            if (dificuldade == 0) {
                switch(fase) {
                    case 0: mapaAtual[i][j] = easyFase1[i][j]; break;
                    case 1: mapaAtual[i][j] = easyFase2[i][j]; break;
                    case 2: mapaAtual[i][j] = easyFase3[i][j]; break;
                    case 3: mapaAtual[i][j] = easyFase4[i][j]; break;
                }
            }
            else if (dificuldade == 1) {
                switch(fase) {
                    case 0: mapaAtual[i][j] = mediumFase1[i][j]; break;
                    case 1: mapaAtual[i][j] = mediumFase2[i][j]; break;
                    case 2: mapaAtual[i][j] = mediumFase3[i][j]; break;
                    case 3: mapaAtual[i][j] = mediumFase4[i][j]; break;
                }
            }
            else if (dificuldade == 2) {
                switch(fase) {
                    case 0: mapaAtual[i][j] = hardFase1[i][j]; break;
                    case 1: mapaAtual[i][j] = hardFase2[i][j]; break;
                    case 2: mapaAtual[i][j] = hardFase3[i][j]; break;
                    case 3: mapaAtual[i][j] = hardFase4[i][j]; break;
                }
            }
        }
    }

    if (dificuldade == 0) { gerarCaixasAleatorias(mapaAtual, 25); quantidadeInimigos = 3; }
    else if (dificuldade == 1) { gerarCaixasAleatorias(mapaAtual, 35); quantidadeInimigos = 5; }
    else if (dificuldade == 2) { gerarCaixasAleatorias(mapaAtual, 45); quantidadeInimigos = 7; }

    portalAtivo = false;
    portalPos = {-1, -1};

    static Personagem p;
    if (fase == 0) {
        p.posicao = {1, 1};
        p.hp = true;
        p.vidas = 1;
        p.raioBomba = 1;
        p.maxBombas = 1;
        p.velocidade = 1;
        p.bombaRelogio = false;
        p.invulneravel = false;
        p.fantasma = false;
    } else {
        p.posicao = {1, 1};
    }

    Inimigo* inimigos = new Inimigo[quantidadeInimigos];
    for (int i = 0; i < quantidadeInimigos; i++) {
        int x, y;
        do {
            x = rand() % TAM;
            y = rand() % TAM;
        } while (mapaAtual[x][y] != 0 || (x == 1 && y == 1) || (x == 1 && y == 2) || (x == 2 && y == 1));

        inimigos[i].posicao.X = x;
        inimigos[i].posicao.Y = y;
        inimigos[i].tempoMover = 0;
        inimigos[i].direcao = rand() % 4;

        if (fase == 3 && i == 0) {
            inimigos[i].isBoss = true;
            inimigos[i].vidas = 3;
        } else {
            inimigos[i].isBoss = false;
            inimigos[i].vidas = 1;
        }
    }

    Bomba b = {{0,0}, false, 0, {{0,0}, false, 0}};
    vector<Bomba> bombasBoss;
    bool jogoAtivo = true;

    if (fase == 0) {
        movimentos = 0;
        bombasUsadas = 0;
        inimigosAbatidos = 0;
        caixasDestruidas = 0;
    }
    DWORD tempoInicio = GetTickCount();

    if (playerName == "") {
        limparTela();
        cout << "Digite o seu nickname: ";
        cin >> playerName;
    }

    limparTela();
    cout << "Fase " << fase + 1 << "\n";
    if (fase == 3) cout << "CUIDADO! O Boss esta a solta!\n";
    cout << "Iniciando o jogo... Prepare-se!\n";
    exibirMensagemStatus("Pressione qualquer tecla para começar...", 0);
    getch();
    limparTela();

    while(jogoAtivo) {
        if (!portalAtivo && verificarVitoria(inimigos, quantidadeInimigos)) {
            posicionarPortal(mapaAtual);
            for (int i = 0; i < TAM; i++) {
                for (int j = 0; j < TAM; j++) if (mapaAtual[i][j] == 5) portalPos = {i, j};
            }
            portalAtivo = true;
        }

        int tempoDecorrido = (GetTickCount() - tempoInicio) / 1000;
        int pontosDinamicos = calcularPontuacaoDinamica<int>(inimigosAbatidos, caixasDestruidas, movimentos, bombasUsadas);
        moverCursorParaInicio();
        renderizarHUD(p, tempoDecorrido, pontosDinamicos, inimigos, quantidadeInimigos);

        renderizarJogo(mapaAtual, p, inimigos, quantidadeInimigos, b, bombasBoss);

        if (_kbhit()) {
            char tecla = getch();
            int nx = p.posicao.X;
            int ny = p.posicao.Y;
            bool moveu = false;

            if(tecla == 'w') { nx--; moveu = true; }
            if(tecla == 's') { nx++; moveu = true; }
            if(tecla == 'a') { ny--; moveu = true; }
            if(tecla == 'd') { ny++; moveu = true; }

            if(tecla == ' ') {
                if (!b.bombaAtiva && !b.explosao.explodindo) {
                    b.tempobomba = GetTickCount();
                    b.bombaAtiva = true;
                    b.posicao = p.posicao;
                    bombasUsadas++;
                }
            }

            if(moveu && verificaCaminho(mapaAtual, nx, ny, b, p.fantasma)) {
                Beep(800, 10); // Bipe super rápido para simular os passos do personagem principal

                if (mapaAtual[nx][ny] >= 6 && mapaAtual[nx][ny] <= 12) {
                    switch(mapaAtual[nx][ny]) {
                        case 6: p.raioBomba++; break;
                        case 7: p.maxBombas++; break;
                        case 8: p.velocidade++; break;
                        case 9: p.vidas++; break;
                        case 10: p.bombaRelogio = true; break;
                        case 11: p.invulneravel = true; break;
                        case 12: p.fantasma = true; break;
                    }
                    Beep(987, 100);
                    Beep(1318, 150);
                    mapaAtual[nx][ny] = 0;
                }

                p.posicao.X = nx;
                p.posicao.Y = ny;
                movimentos++;
            }
        }

        gerenciarBomba(mapaAtual, b, p, inimigos, quantidadeInimigos, jogoAtivo);
        gerenciarBombasBoss(mapaAtual, bombasBoss, p, inimigos, quantidadeInimigos);

        for(int i = 0; i < quantidadeInimigos; i++) {
            moverInimigo(mapaAtual, inimigos[i], b, p, dificuldade);

            // AÇÕES DO BOSS APLICADAS AQUI
            if (inimigos[i].isBoss && inimigos[i].posicao.X != -1) {
                acoesBoss(mapaAtual, inimigos[i], p, bombasBoss);
            }

            if (p.posicao.X == inimigos[i].posicao.X && p.posicao.Y == inimigos[i].posicao.Y && inimigos[i].posicao.X != -1) {
                if(p.invulneravel) {
                    p.invulneravel = false;
                    inimigos[i].posicao.X = -1;
                } else {
                    p.vidas--;
                    if(p.vidas <= 0) jogoAtivo = false;
                    else {
                        p.posicao = {1,1};
                        Beep(300, 200);
                        Beep(200, 300);
                    }
                }
            }
        }

        if (portalAtivo && p.posicao.X == portalPos.X && p.posicao.Y == portalPos.Y) {
            venceuFase = true;
            exibirTelaVitoria();
            jogoAtivo = false;
        }
        else if (!jogoAtivo && !venceuFase) {
            exibirTelaDerrota();
            Sleep(1500);
        }
    }

    limparTela();

    int tempoGasto = (GetTickCount() - tempoInicio) / 1000;
    int totalPontos = calcularPontuacaoDinamica<int>(inimigosAbatidos, caixasDestruidas, movimentos, bombasUsadas);

    if (!venceuFase || fase == quantidadeFases - 1) {
        atualizarRanking(playerName, totalPontos, tempoGasto);
        exibirTelaFinal(totalPontos, tempoGasto);
    }

    delete[] inimigos;
    return venceuFase;
}

void renderizarHUD(Personagem p, int tempoDecorrido, int pontos, Inimigo inimigos[], int qtd) {
    cout << "===============================================\n";
    printf(" TEMPO: %03ds | PONTOS: %04d | VIDAS: %d %s\n", tempoDecorrido, pontos, p.vidas, (p.invulneravel ? "[ESCUDO]" : ""));
    printf(" MOVS : %03d  | BOMB+ : %02d   | FOGO : %d\n", movimentos, p.maxBombas, p.raioBomba);

    int hpBoss = 0;
    for(int k = 0; k < qtd; k++) {
        if(inimigos[k].isBoss && inimigos[k].posicao.X != -1) {
            hpBoss = inimigos[k].vidas;
        }
    }

    cout << " BUFFS: ";
    if (p.fantasma) cout << "[FANTASMA] ";
    if (p.bombaRelogio) cout << "[RELOGIO] ";
    if (!p.fantasma && !p.bombaRelogio) cout << "Nenhum";

    if (hpBoss > 0) cout << "      | BOSS HP: " << hpBoss << " 👹";

    cout << "\n===============================================\n";
}

void renderizarJogo(int mapaAtual[TAM][TAM], Personagem p, Inimigo inimigos[], int qtd, Bomba b, vector<Bomba> &bombasBoss) {
    for (int i = 0; i < TAM; i++) {
        for (int j = 0; j < TAM; j++) {
            if (i == p.posicao.X && j == p.posicao.Y) {
                if (p.fantasma) cout << "😎"; else cout << "🤠";
            }
            else {
                bool desenhouInimigo = false;
                for (int k = 0; k < qtd; k++) {
                    if (i == inimigos[k].posicao.X && j == inimigos[k].posicao.Y && inimigos[k].posicao.X != -1) {
                        if (inimigos[k].isBoss) cout << "👹";
                        else cout << "👻";
                        desenhouInimigo = true;
                        break;
                    }
                }
                if (!desenhouInimigo) {
                    if (b.bombaAtiva && i == b.posicao.X && j == b.posicao.Y) cout << "💣";
                    else {
                        bool ehBombaBoss = false;
                        for (const auto& bb : bombasBoss) {
                            if (bb.bombaAtiva && i == bb.posicao.X && j == bb.posicao.Y) {
                                cout << "☠️";
                                ehBombaBoss = true;
                                break;
                            }
                        }

                        if (!ehBombaBoss) {
                            switch (mapaAtual[i][j]) {
                                case 0: cout << "  "; break;
                                case 1: cout << "🧱"; break;
                                case 2: cout << "📦"; break;
                                case 4: cout << "💥"; break;
                                case 5: cout << "🚪"; break;
                                case 6: cout << "🧪"; break;
                                case 7: cout << "🧨"; break;
                                case 8: cout << "⛸️"; break;
                                case 9: cout << "💖"; break;
                                case 10: cout << "⌚"; break;
                                case 11: cout << "🛡️"; break;
                                case 12: cout << "🛹"; break;
                            }
                        }
                    }
                }
            }
        }
        cout << "\n";
    }
}

void exibirRanking() {
    limparTela();
    cout << "=========================================\n";
    cout << "             RANKING ORDENADO            \n";
    cout << "=========================================\n";
    renderizarLinhasRanking();
    cout << "=========================================\n";
    pausarParaVoltar();
}

void exibirSistemaPontuacao() {
    limparTela();
    cout << "=========================================\n";
    cout << "         CÁLCULO DE PONTUAÇÃO            \n";
    cout << "=========================================\n";
    cout << " A sua pontuação é calculada dinamicamente:\n\n";
    cout << "  +100 pontos por Inimigo Abatido\n";
    cout << "  +20  pontos por Caixa Destruída\n";
    cout << "  -1   ponto por cada Movimento feito\n";
    cout << "  -2   pontos por cada Bomba utilizada\n\n";
    cout << " Estratégia: Seja cirúrgico, gaste poucos passos\n";
    cout << " e use bombas de maneira inteligente!\n";
    cout << "=========================================\n";
    pausarParaVoltar();
}

void exibirDificuldadesEItens() {
    limparTela();
    cout << "=========================================\n";
    cout << "        DIFICULDADES E ITENS             \n";
    cout << "=========================================\n";
    cout << " DIFICULDADES:\n";
    cout << "  • Fácil   : Inimigos lentos e aleatórios.\n";
    cout << "  • Médio   : 50% de chance de Perseguição.\n";
    cout << "  • Difícil : 75% de chance de Perseguição.\n\n";
    cout << " POWER-UPS (CAIXAS):\n";
    cout << "  [🧪] Fogo    [🧨] Bomba+   [⛸️] Patins\n";
    cout << "  [💖] Vida    [⌚] Relógio  [🛡️] Escudo\n";
    cout << "  [🛹] Skate (Atravessa Caixas)\n";
    cout << "=========================================\n";
    pausarParaVoltar();
}

void exibirComoFunciona() {
    limparTela();
    cout << "=========================================\n";
    cout << "         COMO FUNCIONA O JOGO            \n";
    cout << "=========================================\n";
    cout << " * Você controla o Bomberman pelo mapa.\n";
    cout << " * Objetivo: Eliminar todos os inimigos na tela.\n";
    cout << " * Cuidado para não ser pego pelos monstros ou\n";
    cout << "   pela explosão da sua própria bomba!\n\n";
    cout << " COMANDOS:\n";
    cout << "   [W] Mover para Cima\n";
    cout << "   [S] Mover para Baixo\n";
    cout << "   [A] Mover para Esquerda\n";
    cout << "   [D] Mover para Direita\n";
    cout << "   [ESPAÇO] Plantar Bomba\n";
    cout << "=========================================\n";
    pausarParaVoltar();
}

void pausarParaVoltar() {
    cout << "\nPressione qualquer tecla para voltar.";
    getch();
}

void mudarCor(int corTexto) {
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(hConsole, corTexto);
}

void exibirMenuPrincipal() {
    // Logo em ASCII Art com cor Amarela (14)
    mudarCor(14);
    cout << R"(
  ____                  _
 |  _ \                | |
 | |_) | ___  _ __ ___ | |__   ___ _ __ _ __ ___   __ _ _ __
 |  _ < / _ \| '_ ` _ \| '_ \ / _ \ '__| '_ ` _ \ / _` | '_ \
 | |_) | (_) | | | | | | |_) |  __/ |  | | | | | | (_| | | | |
 |____/ \___/|_| |_| |_|_.__/ \___|_|  |_| |_| |_|\__,_|_| |_|
    )" << '\n';

    mudarCor(8); // Cinza escuro para as bordas
    cout << "=================================================================\n";

    mudarCor(11); // Ciano para as opções do menu
    cout << "  [1] \xF0\x9F\x8E\xAE Jogar\n";
    cout << "  [2] \xF0\x9F\x93\x96 Como Funciona o Jogo\n";
    cout << "  [3] \xF0\x9F\x93\xA6 Dificuldades e Itens\n";
    cout << "  [4] \xF0\x9F\x92\xAF Sistema de Pontuacao\n";
    cout << "  [5] \xF0\x9F\x8F\x86 Ranking Geral\n";

    mudarCor(12); // Vermelho para a opção de Sair
    cout << "  [6] \xE2\x9D\x8C Sair\n";

    mudarCor(8);
    cout << "-----------------------------------------------------------------\n";

    mudarCor(15); // Branco para o prompt de escolha
    cout << " Escolha uma opcao: ";
}

bool compararPontuacao(const Ranking &a, const Ranking &b) {
    return a.pontuacao > b.pontuacao;
}

void moverCursorParaInicio() {
    COORD coord = {0, 0};
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), coord);
}

void limparTela() {
    system("cls");
}

void exibirTelaVitoria() {
    limparTela();
    cout << "-------------------------------" << endl;
    cout << "         VOCE VENCEU!!         " << endl;
    cout << "-------------------------------" << endl;
    Sleep(2000);
}

void exibirTelaDerrota() {
    limparTela();
    cout << "-------------------------------" << endl;
    cout << "          GAME OVER!!          " << endl;
    cout << "-------------------------------" << endl;
}

bool verificarVitoria(Inimigo inimigos[], int qtd) {
    for (int i = 0; i < qtd; i++) {
        if (inimigos[i].posicao.X != -1) return false;
    }
    return true;
}

void renderizarLinhasRanking() {
    ifstream arquivo("ranking.txt"); // CORRIGIDO: Salvamento direto na raiz para evitar erro de pasta inexistente
    if (!arquivo.is_open()) {
        cout << "   Nenhum recorde registrado ainda!\n";
        return;
    }
    string linha;
    int posicao = 1;
    while (getline(arquivo, linha)) {
        if (linha.empty()) continue;
        stringstream ss(linha);
        string nome, pontos, bombas, movimentos, caixas, tempo, data;
        getline(ss, nome, ',');
        getline(ss, pontos, ',');
        getline(ss, bombas, ',');
        getline(ss, movimentos, ',');
        getline(ss, caixas, ',');
        getline(ss, tempo, ',');
        getline(ss, data, ',');
        printf("%2dº | %-12s | %5s pts | B:%s | M:%s | C:%s | T:%ss | %s\n", posicao, nome.c_str(), pontos.c_str(), bombas.c_str(), movimentos.c_str(), caixas.c_str(), tempo.c_str(), data.c_str());
        posicao++;
    }
    arquivo.close();
    if (posicao == 1) {
        cout << "   Nenhum recorde registrado ainda!\n";
    }
}

void exibirTelaFinal(int totalPontos, int tempoGasto) {
    limparTela();
    cout << "=========================================\n";
    cout << "           FIM DA PARTIDA                \n";
    cout << "=========================================\n";
    cout << " Tempo gasto         : " << tempoGasto << " segundos\n";
    cout << " Movimentos efetuados: " << movimentos << " (-" << movimentos << " pts)\n";
    cout << " Bombas soltadas     : " << bombasUsadas << " (-" << bombasUsadas * 2 << " pts)\n";
    cout << " Inimigos eliminados : " << inimigosAbatidos << " (+" << inimigosAbatidos * 100 << " pts)\n";
    cout << " Caixas destruídas   : " << caixasDestruidas << " (+" << caixasDestruidas * 20 << " pts)\n";
    cout << "-----------------------------------------\n";
    cout << " PONTUAÇÃO FINAL     : " << (totalPontos < 0 ? 0 : totalPontos) << " pontos\n";
    cout << "=========================================\n";
    cout << "\nPressione qualquer tecla para voltar ao menu.";
    getch();
}

void atualizarRanking(const string &playerName, int totalPontos, int tempoGasto) {
    vector<Ranking> listaRanking;
    ifstream arquivoLeitura("ranking.txt"); // CORRIGIDO
    if (arquivoLeitura.is_open()) {
        string linha;
        while (getline(arquivoLeitura, linha)) {
            if (linha.empty()) continue;
            stringstream ss(linha);
            string nomeToken, pontosToken, bombasToken, movimentosToken, caixasToken, tempoToken, dataToken;
            getline(ss, nomeToken, ',');
            getline(ss, pontosToken, ',');
            getline(ss, bombasToken, ',');
            getline(ss, movimentosToken, ',');
            getline(ss, caixasToken, ',');
            getline(ss, tempoToken, ',');
            getline(ss, dataToken, ',');
            if (!nomeToken.empty() && !pontosToken.empty()) {
                Ranking reg;
                reg.playerName = nomeToken;
                reg.pontuacao = stoi(pontosToken);
                reg.bombas = bombasToken.empty() ? 0 : stoi(bombasToken);
                reg.movimentos = movimentosToken.empty() ? 0 : stoi(movimentosToken);
                reg.caixas = caixasToken.empty() ? 0 : stoi(caixasToken);
                reg.tempo = tempoToken.empty() ? 0 : stoi(tempoToken);
                reg.data = dataToken;
                listaRanking.push_back(reg);
            }
        }
        arquivoLeitura.close();
    }

    time_t now = time(0);
    tm *ltm = localtime(&now);
    char dataStr[20];
    sprintf(dataStr, "%04d-%02d-%02d %02d:%02d", 1900+ltm->tm_year, 1+ltm->tm_mon, ltm->tm_mday, ltm->tm_hour, ltm->tm_min);

    Ranking novoRegistro;
    novoRegistro.playerName = playerName;
    novoRegistro.pontuacao = (totalPontos < 0 ? 0 : totalPontos);
    novoRegistro.bombas = bombasUsadas;
    novoRegistro.movimentos = movimentos;
    novoRegistro.caixas = caixasDestruidas;
    novoRegistro.tempo = tempoGasto;
    novoRegistro.data = dataStr;
    listaRanking.push_back(novoRegistro);

    sort(listaRanking.begin(), listaRanking.end(), compararPontuacao);

    ofstream arquivoEscrita("ranking.txt", ios::trunc); // CORRIGIDO
    if (arquivoEscrita.is_open()) {
        for (const auto &reg : listaRanking) {
            arquivoEscrita << reg.playerName << "," << reg.pontuacao << "," << reg.bombas << "," << reg.movimentos << "," << reg.caixas << "," << reg.tempo << "," << reg.data << "\n";
        }
        arquivoEscrita.close();
    }
}

bool posicaoProtegida(int linha, int coluna) {
    if (linha == 1 && coluna == 1) return true;
    if (linha == 1 && coluna == 2) return true;
    if (linha == 1 && coluna == 3) return true;
    if (linha == 2 && coluna == 1) return true;
    if (linha == 3 && coluna == 1) return true;
    return false;
}

void gerarCaixasAleatorias(int mapaAtual[TAM][TAM], int chanceCaixa) {
    for (int i = 0; i < TAM; i++) {
        for (int j = 0; j < TAM; j++) {
            if (mapaAtual[i][j] == 0 && !posicaoProtegida(i, j)) {
                if (rand() % 100 < chanceCaixa) {
                    mapaAtual[i][j] = 2;
                }
            }
        }
    }
}

int escolherDificuldade() {
    while (true) {
        limparTela();
        cout << "=========================================\n";
        cout << "          ESCOLHA A DIFICULDADE          \n";
        cout << "=========================================\n";
        cout << " [1] Fácil\n";
        cout << " [2] Médio\n";
        cout << " [3] Difícil\n";
        cout << "-----------------------------------------\n";
        cout << " Escolha uma opção: ";

        char opcao = getch();

        if (opcao == '1') return 0;
        if (opcao == '2') return 1;
        if (opcao == '3') return 2;
    }
}

int main() {
    SetConsoleOutputCP(CP_UTF8);
    srand(time(NULL));

    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO cursorInfo;
    GetConsoleCursorInfo(out, &cursorInfo);
    cursorInfo.bVisible = false;
    SetConsoleCursorInfo(out, &cursorInfo);

    bool tocarMusicaMenu = true; // CORRIGIDO: Controle da música do menu

    while(true) {
        if (tocarMusicaMenu) {
            PlaySound(TEXT("C:\\Users\\lucas\\OneDrive\\Documentos\\CC\\bomberman\\resources\\sounds\\intro.wav"), NULL, SND_FILENAME | SND_ASYNC | SND_LOOP | SND_NODEFAULT);
            tocarMusicaMenu = false;
        }

        limparTela();
        exibirMenuPrincipal();

        char opcaoMenu = getch();

        if (opcaoMenu == '1') {
            PlaySound(NULL, 0, 0); // Desliga a música para começar o jogo

            int dificuldade = escolherDificuldade();
            playerName = "";

            for (int fase = 0; fase < quantidadeFases; fase++) {
                bool venceu = iniciarJogo(dificuldade, fase);
                if (!venceu) break;
            }
            tocarMusicaMenu = true;
        }
        else if (opcaoMenu == '2') exibirComoFunciona();
        else if (opcaoMenu == '3') exibirDificuldadesEItens();
        else if (opcaoMenu == '4') exibirSistemaPontuacao();
        else if (opcaoMenu == '5') exibirRanking();
        else if (opcaoMenu == '6') {
            limparTela();
            cout << "Obrigado por jogar! Saindo...\n";
            break;
        }
    }
    return 0;
}