// Agatha Regis Chiappetta de Oliveira - 15479576
// Kate Sophia Amaral Ribeiro - 16879786

#include <iostream>
#include <thread>
#include <atomic>
#include <semaphore.h>
#include <raylib.h>
#include <unistd.h>
using namespace std;

// VARIÁVEIS GLOBAIS
//******************************************************
const int LARGURA = 800;			// largura do board
const int ALTURA = 600;				// altura do board (proporção 4:3)
const int TAM_X = 25;				// largura das raquetes
const int TAM_Y = 100;				// altura das raquetes
const int DIST_BORDA = 15;			// comprimento vertical das bordas do mapa
const int TAM_DIV = 15;				// tamanho de cada quadradinho da divisória

const float VEL_RAQUETE = 400.0f;	// velocidade das raquetes
const int SLEEP_TIME = 10000;		// 16ms de espera (cerca de 60 passos/s)
float passo = VEL_RAQUETE * SLEEP_TIME / 1000000.f;

sem_t mutex;	// semáforo que protege j[]
atomic<bool> rodando(true); // variável booleana atômica (ao que parece ela é thread-safe) 
//******************************************************

// classe que define coisas básicas sobre cada raquete
class Jogador{
	public:
		float x, y;		// posição atual (x não muda, mas existe para desenhar a raquete)
		float d;	// direçao de movimento desejada


	// espaço para definições de funções adicionais possivelmente necessárias

	Jogador(float X, float Y, float D){
		x = X;
		y = Y;
		d = D;
	}
};
// define posições iniciais para cada jogador
Jogador j[2] = {
	Jogador(50, ALTURA/2 - TAM_Y/2, 0), 
	Jogador(LARGURA - TAM_X - 50, ALTURA/2 - TAM_Y/2, 0)
};

// thread que INTERPRETA o movimento de cada jogador
//******************************************************
void *threadJogador(void *arg){
	// pelo id do arg, descobre o jogador cuja thread está ativa agora
	int id = *(int*)arg;

	// loop principal da thread: atualiza a posição do jogador id (0 ou 1)
	while(rodando){

		// entra na região crítica
		sem_wait(&mutex);

		j[id].y += j[id].d * passo; // atualiza posição da raquete

		// checa colisão com a parede
		if(j[id].y < 0 + DIST_BORDA) j[id].y = 0 + DIST_BORDA;
		if(j[id].y > ALTURA - TAM_Y - DIST_BORDA) j[id].y = ALTURA - TAM_Y - DIST_BORDA;

		// sai da região crítica
		sem_post(&mutex);
		usleep(SLEEP_TIME);		// regulador de velocidade
	}
	return nullptr;
}
//******************************************************


// main
//******************************************************
int main(void){

	InitWindow(LARGURA, ALTURA, "pong");	// tamanho da janela
	SetTargetFPS(60);					// FPS desejado
	sem_init(&mutex, 0, 1);			// inicializa o semáforo mutex


	// inicialização das threads
	int ids[2] = {0, 1};
	pthread_t t[2];
	for(int i = 0; i < 2; i++){
		pthread_create(&t[i], nullptr, threadJogador, &ids[i]);
	}


	// loop principal do jogo
	while(!WindowShouldClose()){

		// a thread principal (main) lê as entradas e atualiza as posições na tela
		int d0 = IsKeyDown(KEY_S) - IsKeyDown(KEY_W);
		int d1 = IsKeyDown(KEY_DOWN) - IsKeyDown(KEY_UP); // iskeydownkeydown

        // passando a leitura atual para cada objeto jogador
        sem_wait(&mutex);
        j[0].d = d0;
        j[1].d = d1;
        // cópia p desenhar
        Jogador copia[2] = {j[0], j[1]};
        sem_post(&mutex);

        // desenhando a tela
        BeginDrawing();
        ClearBackground(RAYWHITE);	// fundo branco

        // bordas do mapa
        DrawRectangle(0, 0, LARGURA, DIST_BORDA, BLACK);
        DrawRectangle(0, ALTURA - DIST_BORDA, LARGURA, DIST_BORDA, BLACK);

        // divisória do mapa
        for(int i = 0; i < ((ALTURA-DIST_BORDA*2) / TAM_DIV+5); i++){
        	DrawRectangle(LARGURA/2, DIST_BORDA + 25 * i, TAM_DIV, TAM_DIV, BLACK);
        }

        // desenhando cada jogador
        DrawRectangle((int)copia[0].x, (int)copia[0].y, TAM_X, TAM_Y, BLACK);
        DrawRectangle((int)copia[1].x, (int)copia[1].y, TAM_X, TAM_Y, BLACK);
        EndDrawing();

	}

	// desliga o loop principal da thread
	rodando.store(false);
	// libera recursos alocados a cada thread
	for(int i = 0; i < 2; i++){
		pthread_join(t[i], nullptr);
	}
	// destroi o semáforo utilizado
	sem_destroy(&mutex);

	CloseWindow();

	return 0;
}