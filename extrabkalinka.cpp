#include <stdio.h>
#include <stdlib.h>

#define TAMANHO 3

// vou definir o tabuleiro como uma matriz de caracteres
char tabuleiro[TAMANHO][TAMANHO];



// função para mostrar o tabuleiro com a formatação Delamaro style
void mostrartabuleiro(){
    printf("\n");

    int i, j;   // para loops

    for(i = 0; i < TAMANHO; i++){
        for(j = 0; j < TAMANHO; j++){
            printf(" %c", tabuleiro[i][j]); // printa o conteúdo


            // printa as paredes
            if(j < 2){
                printf(" |");
            }
        }

        printf("\n");

        // as bordas de cima/baixo
        if(i < 2){
            printf("---+---+---\n");
        }

    }

    printf("\n");
}


// função para verificar se há algum vencedor
int verificarvitoria(char jogador){
    int i;

    // se houver 3 seguidos do mesmo jogador horizontalmente ou verticalmente
    // return 1 = jogo acaba
    for(i = 0; i < TAMANHO; i++){

        if(tabuleiro[i][0] == jogador && tabuleiro[i][1] == jogador && tabuleiro[i][2] == jogador){
            return 1;
        }

        if(tabuleiro[0][i] == jogador && tabuleiro[1][i] == jogador && tabuleiro[2][i] == jogador){
            return 1;
        }
    }

    // para as diagonais
    // diagonal principal
    if(tabuleiro[0][0] == jogador && tabuleiro[1][1] == jogador && tabuleiro[2][2] == jogador){
        return 1;
    }

    // a outra diagonal
    if(tabuleiro[0][2] == jogador && tabuleiro[1][1] == jogador && tabuleiro[2][0] == jogador){
        return 1;
    }

    // se chegou aqui, jogo continua
    return 0;
}

// função para verificar se há algum empate
// se houver espaços livres, então não há empate
int verificarempate(){
    int i, j;   // para loop
    

    // loop
    for(i = 0; i < TAMANHO; i++){
        for(j = 0; j < TAMANHO; j++){

            // checa se há espaço livre no tabuleiro
            if(tabuleiro[i][j] == ' '){
                return 0;   // se tiver, sai da função
            }
        }
    }

    return 1;   // se não tiver, o jogo acaba
}



// main
int main(){
    int i, j;
    for(i = 0; i < 3; i++){
        for(j = 0; j < 3; j++){
            tabuleiro[i][j] = 'O';
        }
    }

    mostrartabuleiro();

    return 0;
}
