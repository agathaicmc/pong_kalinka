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
const int TAM_SCORE = 60;			// tamanho da fonte da pontuação

const float VEL_RAQUETE = 425.0f;	// velocidade das raquetes
const float VEL_INI_BOLA = 350.f;	// velocidade inicial da bolinha
const float MAX_VEL = 600.0f;		// velocidade máxima da bolinha
const int SLEEP_TIME = 10000;		// 10ms de espera
float passo = VEL_RAQUETE * SLEEP_TIME / 1000000.f;

sem_t mutex;						// semáforo que protege o estado compartilhado (j[] e b)
atomic<bool> rodando(true); 		// variável booleana atômica (ao que parece ela é thread-safe)
bool fimDeJogo = false;				// variável booleana que controla o fim do jogo
int vencedor = -1;					// jogador que venceu
const int PONTOS_VITORIA = 10;		// qtd de pontos para vencer o jogo

// definição de classes
//******************************************************

// classe que define coisas básicas sobre cada raquete
class Jogador{
	public:
		float x, y;		// posição atual (x não muda, mas existe para desenhar a raquete)
		float d;		// direçao de movimento desejada
		int score;		// pontuação do jogador

	// toda a lógica de movimento das raquetes é feita na thread threadJogador

	Jogador(float X, float Y, float D){x = X; y = Y; d = D; score = 0;}
};

class Bolinha{
	public:
		float x, y;				// posição atual da bolinha
		float vel_x, vel_y;		// velocidade da bolinha

	// toda a lógica da bolinha, incluindo física é feita na thread threadBolinha

	Bolinha(float X, float Y){x = X; y = Y; vel_x = VEL_INI_BOLA; vel_y = 0;}
};

// define posições iniciais para cada jogador
Jogador j[2] = {
	Jogador(50, ALTURA/2 - TAM_Y/2, 0), 
	Jogador(LARGURA - TAM_X - 50, ALTURA/2 - TAM_Y/2, 0)
};

// define posição inicial da bolinha
Bolinha b = Bolinha(LARGURA/2 - TAM_BOLINHA/2, ALTURA/2 - TAM_BOLINHA/2);


// threads do jogo 
//******************************************************
// INTERPRETA o movimento das raquetes
void *threadJogador(void *arg){
	// pelo id do arg, descobre o jogador cuja thread está ativa agora
	int id = *(int*)arg;

	// loop principal da thread: atualiza a posição do jogador id (0 ou 1)
	while(rodando){

		if(!fimDeJogo){

			// entra na região crítica: qualquer acesso de leitura ou escrita em j[] deve ser protegido pelo mutex
			sem_wait(&mutex);

			j[id].y += j[id].d * passo; // atualiza posição da raquete

			// checa colisão com a parede
			if(j[id].y < 0 + DIST_BORDA) j[id].y = 0 + DIST_BORDA;
			if(j[id].y > ALTURA - TAM_Y - DIST_BORDA) j[id].y = ALTURA - TAM_Y - DIST_BORDA;

			// sai da região crítica
			sem_post(&mutex);
			usleep(SLEEP_TIME);		// regulador de velocidade
		}
	}
	return nullptr;
}

// lógica completa de movimento da bolinha
void *threadBolinha(void *arg){

	while(rodando){

		// existe ou outro if(!fimDeJogo dentro deste pq é possível q esta variável seja alterada dps de ja entrar neste if)
		if(!fimDeJogo){

			// entra na região crítica: qualquer acesso de leitura ou escrita em j[] ou em b deve ser protegido pelo mutex
			sem_wait(&mutex);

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
				float centro_b_y = ny + TAM_BOLINHA/2;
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
				float centro_b_y = ny + TAM_BOLINHA/2;
				float centro_j_y = j[1].y + TAM_Y/2;

				// posição de colisão relativa ao centro da raquete (-1.0 a 1.0)
				float pos_colisao = (centro_b_y - centro_j_y)/(TAM_Y/2);

				// atualiza a velocidade vertical
				b.vel_y = pos_colisao * MAX_VEL;

				// incremento de velocidade horizontal a cada colisão capado pela velocidade máxima
				(b.vel_x * 1.05 > MAX_VEL) ? b.vel_x = MAX_VEL : b.vel_x *= 1.05;
			}

			// atualiza de fato as posições
			b.x = nx;
			b.y = ny;

			// checagens de pontuações

			if(b.x > LARGURA){
				// caso a bolinha tenha passado do limite direito, o jogador da esquerda pontua
				
				j[0].score++;

				// caso algum jogador tenha 10 pontos, seta como true a variável de fim de jogo
				if(j[0].score >= PONTOS_VITORIA){
					fimDeJogo = true;
					vencedor = 0;
				}

				// apenas reinicia a posição da bola caso não seja fim de jogo
				if(!fimDeJogo){

					// sai da região crítica para o sleep (tempo de reset da bolinha)
					sem_post(&mutex);

					usleep(1000000); 					// espera 1s

					sem_wait(&mutex);
					b.vel_x = VEL_INI_BOLA; 			// reseta a velocidade horizontal
					b.x = LARGURA/2 - TAM_BOLINHA/2; 	// reposiciona a bolinha no centro

					// centro do jogador da direita
					float centro_j_y = j[1].y + TAM_Y/2;
					b.y = centro_j_y;					// reposiciona a bolinha na altura do jogador que perdeu o turno

			
					(centro_j_y > ALTURA/2) ? b.vel_y = VEL_INI_BOLA : b.vel_y = -1*VEL_INI_BOLA;
				}

			}

			if(b.x < 0 - TAM_BOLINHA){
				// caso a bolinha tenha passado do limite direito, o jogador da esquerda pontua
				
				j[1].score++;

				// caso algum jogador tenha 10 pontos, seta como true a variável de fim de jogo
				if(j[1].score >= PONTOS_VITORIA){
					fimDeJogo = true;
					vencedor = 1;
				}

				// apenas reinicia a posição da bola caso não seja fim de jogo
				if(!fimDeJogo){
					// sai da região crítica para o sleep (tempo de reset da bolinha)
					sem_post(&mutex);

					usleep(1000000); 					// espera 1s

					sem_wait(&mutex);
					b.vel_x = -1*VEL_INI_BOLA; 			// reseta a velocidade horizontal
					b.x = LARGURA/2 - TAM_BOLINHA/2; 	// reposiciona a bolinha no centro

					// centro do jogador da esquerda
					float centro_j_y = j[0].y + TAM_Y/2;
					b.y = centro_j_y;					// reposiciona a bolinha na altura do jogador que perdeu o turno	

					(centro_j_y > ALTURA/2) ? b.vel_y = VEL_INI_BOLA : b.vel_y = -1*VEL_INI_BOLA;
				}
			}

			sem_post(&mutex);
			usleep(SLEEP_TIME);
		}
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


	// inicialização das threads

	// threads das raquetes
	int ids[2] = {0, 1};
	pthread_t t[2];
	for(int i = 0; i < 2; i++){
		pthread_create(&t[i], nullptr, threadJogador, &ids[i]);
	}

	// thread da bolinha
	pthread_t t_b;
	pthread_create(&t_b, nullptr, threadBolinha, nullptr);

	// carrega fonte para imprimir pontuação
	Font mono = LoadFontEx("Assets/DejaVuSansMono.ttf", TAM_SCORE, nullptr, 0);
    SetTextureFilter(mono.texture, TEXTURE_FILTER_BILINEAR);


	// loop principal do jogo
	while(!WindowShouldClose()){

		// a thread principal (main) lê as entradas e atualiza as posições na tela
		int d0 = IsKeyDown(KEY_S) - IsKeyDown(KEY_W);
		int d1 = IsKeyDown(KEY_DOWN) - IsKeyDown(KEY_UP); // iskeydownkeydown

        // entra na região crítica: qualquer acesso de leitura ou escrita em j[] deve ser protegido pelo mutex
        sem_wait(&mutex);

        // passando a leitura atual para cada objeto jogador
        j[0].d = d0;
        j[1].d = d1;
        // cópia p desenhar
        Jogador copia[2] = {j[0], j[1]};
        Bolinha copia_bolinha = b;

        bool copia_fim = fimDeJogo;
        int copia_vencedor = vencedor;

        sem_post(&mutex);

        // desenhando a tela
        BeginDrawing();
        ClearBackground(BLACK);	// fundo 

        // divisória do mapa
        for(int i = 0; i < ((ALTURA-DIST_BORDA*2) / TAM_DIV+5); i++){
        	DrawRectangle(LARGURA/2 - TAM_DIV/2, DIST_BORDA + 25 * i, TAM_DIV, TAM_DIV, DARKGRAY);
        }

        // bordas do mapa
        DrawRectangle(0, 0, LARGURA, DIST_BORDA, LIGHTGRAY);
        DrawRectangle(0, ALTURA - DIST_BORDA, LARGURA, DIST_BORDA, LIGHTGRAY);

        // desenhando cada jogador
        DrawRectangle((int)copia[0].x, (int)copia[0].y, TAM_X, TAM_Y, LIGHTGRAY);
        DrawRectangle((int)copia[1].x, (int)copia[1].y, TAM_X, TAM_Y, LIGHTGRAY);

        // desenhando a pontuação de cada jogador (essa eu não descobri por mim mesma)
        const char *s0 = TextFormat("%d", copia[0].score);		// texto da pontuação esquerda
        const char *s1 = TextFormat("%d", copia[1].score);		// texto da pontuação direita
        Vector2 m0 = MeasureTextEx(mono, s0, TAM_SCORE, 0);		// mede o tamanho do texto segundo estes parâmetros

        // aqui subtrai-se m0.x para caso a pontuação chegue em dois dígitos, não sendo necessário em s1 pois o texto cresce para a direita
        DrawTextEx(mono, s0, {(float)(LARGURA/2 - TAM_DIV/2 - 30) - m0.x, (float)(10 + DIST_BORDA)}, TAM_SCORE, 0, WHITE);
        DrawTextEx(mono, s1, {(float)(LARGURA/2 + TAM_DIV/2 + 30), (float)(10 + DIST_BORDA)}, TAM_SCORE, 0, WHITE);

        // desenhando a bolinha
        DrawRectangle(copia_bolinha.x, copia_bolinha.y, TAM_BOLINHA, TAM_BOLINHA, LIGHTGRAY);

        // mensagem de fim de jogo;
        if(copia_fim) {
		    const char *msg = TextFormat("Jogador %d ganhou!", copia_vencedor + 1);
		    const char *sub = "Pressione ENTER para reiniciar";
		    Vector2 m  = MeasureTextEx(mono, msg, TAM_SCORE, 0);
		    Vector2 m2 = MeasureTextEx(mono, sub, TAM_SCORE/2, 0);
		    DrawTextEx(mono, msg, {(LARGURA - m.x)/2, ALTURA/2 - 40}, TAM_SCORE, 0, WHITE);
		    DrawTextEx(mono, sub, {(LARGURA - m2.x)/2, ALTURA/2 + 20}, TAM_SCORE/2, 0, WHITE);

		    if(IsKeyPressed(KEY_ENTER)){
		    	sem_wait(&mutex);
		    	j[0].score = j[1].score = 0;
		    	j[0].y = j[1].y = ALTURA/2 - TAM_Y/2;
		    	b.x = LARGURA/2 - TAM_BOLINHA/2;
		    	b.y = ALTURA/2 - TAM_BOLINHA/2;
		    	b.vel_x = VEL_INI_BOLA;
		    	b.vel_y = 0;
		    	fimDeJogo = false;
		    	vencedor = -1;
		    	sem_post(&mutex);
		    }
		}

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

	CloseWindow();

	return 0;
}