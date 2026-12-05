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
const int LARGURA = 640;
const int ALTURA = 480;
const int TAM_X = 10;
const int TAM_Y = 50;

sem_t mutex;	// semáforo que protege j[] (ainda não irei usar pq quero entender oq exatamente ele faz)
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

		j[id].y += j[id].d * 4; // atualiza posição da raquete

		// checa colisão com a parede
		if(j[id].y < 0) j[id].y = 0;
		if(j[id].y > ALTURA - TAM_Y) j[id].y = ALTURA - TAM_Y;

		// sai da região crítica
		sem_post(&mutex);
		usleep(16000);		// limite de passos por segundo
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

        // desenhando na tela cada jogador
        BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawRectangle((int)copia[0].x, (int)copia[0].y, 10, 50, GREEN);
        DrawRectangle((int)copia[1].x, (int)copia[1].y, 10, 50, RED);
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