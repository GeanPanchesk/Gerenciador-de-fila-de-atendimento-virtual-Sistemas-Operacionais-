#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <errno.h>
#include <ctype.h>

#include "fila.h"

// Leitura de entrada sem deixar restos no terminal
static int ler_entrada(char *entrada, size_t tamanho)
{
    int c;

    if (!fgets(entrada, tamanho, stdin))
        return 0;

    if (!strchr(entrada, '\n') && !feof(stdin)) {
        c = getchar();
        if (c != '\n' && c != EOF) {
            while ((c = getchar()) != '\n' && c != EOF)
                ;
            printf("Entrada muito longa!\n");
            return -1;
        }
    }

    return 1;
}

// Leitura das informacoes
static void consultar(const char *caminho)
{
    char buffer[256];
    ssize_t n;

    int fd = open(caminho, O_RDONLY);

    if (fd < 0) {
        perror("Erro ao abrir");
        return;
    }

    while ((n = read(fd, buffer, sizeof(buffer))) > 0)
        fwrite(buffer, 1, n, stdout);

    if (n < 0)
        perror("Erro na leitura");

    close(fd);
}

// Envio de comandos escritos
static void enviar(const char *caminho, const char *texto)
{
    int fd = open(caminho, O_WRONLY);

    if (fd < 0) {
        perror("Erro ao abrir");
        return;
    }

    size_t tamanho = strlen(texto);
    ssize_t n = write(fd, texto, tamanho);

    if (n < 0)
        perror("Erro na escrita");
    else if ((size_t)n != tamanho)
        fprintf(stderr, "Escrita incompleta!\n");
    else
        printf("Operacao realizada com sucesso!\n");

    close(fd);
}

int main(void)
{
    int fd, opcao, senha;
    char entrada[64];

    fd = open("/dev/fila", O_RDWR);

    if (fd < 0) {
        perror("Erro ao abrir dispositivo");
        return 1;
    }

    while (1) {
        printf("\n===== GERENCIADOR DE FILA =====\n");
        printf("1 - Gerar senha\n");
        printf("2 - Chamar senha\n");
        printf("3 - Finalizar atendimento\n");
        printf("4 - Limpar fila\n");
        printf("5 - Consultar tamanho da fila\n");
        printf("6 - Consultar estado da fila\n");
        printf("7 - Consultar estatisticas\n");
        printf("8 - Alterar capacidade\n");
        printf("9 - Enviar comando escrito\n");
        printf("0 - Sair\n");
        printf("Opcao: ");

        int leitura = ler_entrada(entrada, sizeof(entrada));

        if (leitura == 0)
            break;

        if (leitura < 0)
            continue;

        char *fim;
        errno = 0;
        long valor = strtol(entrada, &fim, 10);

        if (fim == entrada || errno == ERANGE || valor < 0 || valor > 9) {
            printf("Opcao invalida!\n");
            continue;
        }

        while (isspace((unsigned char)*fim))
            fim++;

        if (*fim != '\0') {
            printf("Opcao invalida!\n");
            continue;
        }

        opcao = (int)valor;

        switch (opcao) {
            case 1:
                if (ioctl(fd, FILA_GERAR, &senha) < 0)
                    perror("Erro ao gerar senha");
                else
                    printf("Senha gerada: %03d\n", senha);
                break;

            case 2:
                if (ioctl(fd, FILA_CHAMAR, &senha) < 0)
                    perror("Erro ao chamar senha");
                else
                    printf("Senha chamada: %03d\n", senha);
                break;

            case 3:
                if (ioctl(fd, FILA_FINALIZAR, (void *)0) < 0)
                    perror("Erro ao finalizar");
                else
                    printf("Atendimento finalizado!\n");
                break;

            case 4:
                if (ioctl(fd, FILA_LIMPAR, (void *)0) < 0)
                    perror("Erro ao limpar");
                else
                    printf("Fila de espera limpa!\n");
                break;

            case 5:
                if (ioctl(fd, FILA_TAMANHO, &senha) < 0)
                    perror("Erro na consulta");
                else
                    printf("Senhas aguardando: %d\n", senha);
                break;

            case 6:
                consultar("/dev/fila");
                break;

            case 7:
                consultar("/proc/fila");
                break;

            case 8:
                printf("Nova capacidade: ");

                if (ler_entrada(entrada, sizeof(entrada)) == 1)
                    enviar("/proc/fila", entrada);
                break;

            case 9:
                printf("Comando (gerar, chamar, finalizar, limpar): ");

                if (ler_entrada(entrada, sizeof(entrada)) == 1)
                    enviar("/dev/fila", entrada);
                break;

            case 0:
                close(fd);
                return 0;

            default:
                printf("Opcao invalida!\n");
        }
    }

    close(fd);
    return 0;
}