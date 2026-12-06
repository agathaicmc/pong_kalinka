// Agatha Regis Chiappetta de Oliveira - 15479576
// Kate Sophia Amaral Ribeiro - 16879786
// Rafaela Dâmaso Breseghello - 15485055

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
const int TAM_BOLINHA = 15;			// tamanho da bolinha

const float VEL_RAQUETE = 400.0f;	// velocidade das raquetes
const float VEL_INI_BOLA = 300.f;	// velocidade inicial da bolinha
const float MAX_VEL = 600.0f;		// velocidade máxima da bolinha
const int SLEEP_TIME = 10000;		// 16ms de espera (cerca de 60 passos/s)
float passo = VEL_RAQUETE * SLEEP_TIME / 1000000.f;

sem_t mutex;		// semáforo que protege j[]
sem_t mut_bolinha;	// semáforo que protege b
atomic<bool> rodando(true); // variável booleana atômica (ao que parece ela é thread-safe) 

// definição de classes
//******************************************************

// classe que define coisas básicas sobre cada raquete
class Jogador{
	public:
		float x, y;		// posição atual (x não muda, mas existe para desenhar a raquete)
		float d;		// direçao de movimento desejada


	// espaço para definições de funções adicionais possivelmente necessárias

	Jogador(float X, float Y, float D){x = X; y = Y; d = D;}
};

class Bolinha{
	public:
		float x, y;				// posição atual da bolinha
		float vel_x, vel_y;		// velocidade da bolinha

	// espaço para definições de funções adicionais possivelmente necessárias

	Bolinha(float X, float Y){
		x = X; y = Y; vel_x = VEL_INI_BOLA; vel_y = 0;
	}
};

// define posições iniciais para cada jogador
Jogador j[2] = {
	Jogador(50, ALTURA/2 - TAM_Y/2, 0), 
	Jogador(LARGURA - TAM_X - 50, ALTURA/2 - TAM_Y/2, 0)
};

// define posição inicial da bolinha
Bolinha b = Bolinha(LARGURA/2, ALTURA/2);


// threads do jogo 
//******************************************************
// INTERPRETA o movimento das raquetes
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

// lógica completa de movimento da bolinha
void *threadBolinha(void *arg){

	while(rodando){

		// entra na região crítica
		sem_wait(&mut_bolinha);

		// incrementos em pixels nas coordenadas x e y
		float passo_x = b.vel_x * SLEEP_TIME / 1000000.f;
		float passo_y = b.vel_y * SLEEP_TIME / 1000000.f;

		// calcula nova posição
		float nx = b.x + passo_x;
		float ny = b.y + passo_y;

		// colisão com as bordas de cima e de baixo
		if(ny < 0 + DIST_BORDA){
			ny = ny - 2 * passo_y;
			b.vel_y *= -1;
		}

		if(ny > ALTURA - TAM_BOLINHA - DIST_BORDA){
			ny = ny - 2 * passo_y;
			b.vel_y *= -1;
		}
		
		// colisão com as raquetes
		Rectangle bolinha = {nx, ny, TAM_BOLINHA, TAM_BOLINHA};
		Rectangle raquete_Esq = {j[0].x, j[0].y, TAM_X, TAM_Y};
		Rectangle raquete_Dir = {j[1].x, j[1].y, TAM_X, TAM_Y};

		if(CheckCollisionRecs(bolinha, raquete_Esq)){
			nx = nx - 2 * passo_x;	// inverte posição da bolinha
			b.vel_x *= -1;						// inverte direção da bolinha

			// encontrando centros verticais da bolinha e da raquete:
			float centro_b_y = b.y + TAM_BOLINHA/2;
			float centro_j_y = j[0].y + TAM_Y/2;

			// posição de colisão relativa ao centro da raquete (-1.0 a 1.0)
			float pos_colisao = (centro_b_y - centro_j_y)/(TAM_Y/2);

			// atualiza a velocidade vertical
			b.vel_y = pos_colisao * MAX_VEL;

			// incremento de velocidade a cada colisão capado pela velocidade máxima
			(b.vel_x * 1.05 > MAX_VEL) ? b.vel_x = MAX_VEL : b.vel_x *= 1.05;
		}

		if(CheckCollisionRecs(bolinha, raquete_Dir)){
			nx = nx - 2 * passo_x;	// inverte posição da bolinha
			b.vel_x *= -1;						// inverte direção da bolinha

			// encontrando centros verticais da bolinha e da raquete:
			float centro_b_y = b.y + TAM_BOLINHA/2;
			float centro_j_y = j[1].y + TAM_Y/2;

			// posição de colisão relativa ao centro da raquete (-1.0 a 1.0)
			float pos_colisao = (centro_b_y - centro_j_y)/(TAM_Y/2);

			// atualiza a velocidade vertical
			b.vel_y = pos_colisao * MAX_VEL;

			// incremento de velocidade horizontal a cada colisão capado pela velocidade máxima
			(b.vel_x * 1.05 > MAX_VEL) ? b.vel_x = MAX_VEL : b.vel_x *= 1.05;
		}

		else b.x = nx;
		b.x = nx;
		b.y = ny;


		sem_post(&mut_bolinha);
		usleep(SLEEP_TIME);
	}

	return nullptr;
}

//******************************************************


// main
//******************************************************
int main(void){

	InitWindow(LARGURA, ALTURA, "pong");	// tamanho da janela
	SetTargetFPS(60);						// FPS desejado
	sem_init(&mutex, 0, 1);					// inicializa o semáforo mutex
	sem_init(&mut_bolinha, 0, 1);			// inicializa o semáforo mutex da bolinha


	// inicialização das threads

	// threads das raquetes
	int ids[2] = {0, 1};
	pthread_t t[2];
	for(int i = 0; i < 2; i++){
		pthread_create(&t[i], nullptr, threadJogador, &ids[i]);
	}

	pthread_t t_b;
	pthread_create(&t_b, nullptr, threadBolinha, nullptr);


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
        ClearBackground(BLACK);	// fundo 

        // divisória do mapa
        for(int i = 0; i < ((ALTURA-DIST_BORDA*2) / TAM_DIV+5); i++){
        	DrawRectangle(LARGURA/2, DIST_BORDA + 25 * i, TAM_DIV, TAM_DIV, DARKGRAY);
        }

        // bordas do mapa
        DrawRectangle(0, 0, LARGURA, DIST_BORDA, LIGHTGRAY);
        DrawRectangle(0, ALTURA - DIST_BORDA, LARGURA, DIST_BORDA, LIGHTGRAY);

        // desenhando cada jogador
        DrawRectangle((int)copia[0].x, (int)copia[0].y, TAM_X, TAM_Y, LIGHTGRAY);
        DrawRectangle((int)copia[1].x, (int)copia[1].y, TAM_X, TAM_Y, LIGHTGRAY);

        // desenhando a bolinha
        DrawRectangle(b.x, b.y, TAM_BOLINHA, TAM_BOLINHA, LIGHTGRAY);

        EndDrawing();
	}

	// desliga o loop principal da thread
	rodando.store(false);
	// libera recursos alocados a cada thread
	for(int i = 0; i < 2; i++){
		pthread_join(t[i], nullptr);
	}

	pthread_join(t_b, nullptr);
	// destroi o semáforo utilizado
	sem_destroy(&mutex);
	sem_destroy(&mut_bolinha);

	CloseWindow();

	return 0;
}