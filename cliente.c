
#include <stdio.h>      // printf(), perror(), fprintf(), fgets(), fwrite()
#include <stdlib.h>     // strtol()
#include <string.h>     // strlen(), strchr()
#include <fcntl.h>      // open() e flags O_RDONLY, O_WRONLY, O_RDWR
#include <unistd.h>     // read(), write(), close()
#include <sys/ioctl.h>  // ioctl()
#include <errno.h>      // errno, ERANGE
#include <ctype.h>      // isspace()

#include "fila.h"       // Comandos ioctl e definições compartilhadas com o módulo

/*
 * Realiza a leitura de uma entrada do teclado.
 *
 * Evita que caracteres excedentes permaneçam no buffer de entrada,
 * descartando o restante da linha quando ela ultrapassa o limite.
 *
 * Retornos:
 *  1: leitura realizada com sucesso.
 *  0: fim da entrada (EOF).
 * -1: entrada muito longa.
 */
static int ler_entrada(char *entrada, size_t tamanho)
{
    int c;

    // Lê uma linha do terminal, respeitando o tamanho do buffer.
    if (!fgets(entrada, tamanho, stdin))
        return 0;

    // Verifica se a linha não terminou com '\n'.
    // Isso pode indicar que o buffer foi preenchido.
    if (!strchr(entrada, '\n') && !feof(stdin)) {

        // Consome o próximo caractere da entrada.
        c = getchar();

        // Se ainda existem caracteres na mesma linha,
        // descarta o restante para evitar interferência
        // na próxima leitura.
        if (c != '\n' && c != EOF) {
            while ((c = getchar()) != '\n' && c != EOF)
                ;

            printf("Entrada muito longa!\n");
            return -1;
        }
    }

    return 1;
}

/*
 * Consulta informações de um arquivo do sistema.
 *
 * Abre o caminho recebido somente para leitura e utiliza
 * read() para obter os dados disponibilizados pelo módulo.
 *
 * Pode ser utilizado tanto para consultar /dev/fila
 * quanto para consultar /proc/fila.
 */
static void consultar(const char *caminho)
{
    char buffer[256];
    ssize_t n;

    // Abre o arquivo ou dispositivo em modo de leitura.
    int fd = open(caminho, O_RDONLY);

    if (fd < 0) {
        perror("Erro ao abrir");
        return;
    }

    // Lê os dados em blocos de até 256 bytes.
    // A leitura continua enquanto houver dados disponíveis.
    while ((n = read(fd, buffer, sizeof(buffer))) > 0)

        // Exibe no terminal exatamente a quantidade de bytes lidos.
        fwrite(buffer, 1, n, stdout);

    // Verifica se a leitura terminou devido a algum erro.
    if (n < 0)
        perror("Erro na leitura");

    // Libera o descritor do arquivo.
    close(fd);
}

/*
 * Envia informações para um arquivo ou dispositivo.
 *
 * Utiliza write() para transmitir uma sequência de caracteres
 * ao módulo do kernel.
 *
 * Pode ser utilizado para enviar comandos ao /dev/fila
 * ou alterar a capacidade por meio de /proc/fila.
 */
static void enviar(const char *caminho, const char *texto)
{
    // Abre o destino somente para escrita.
    int fd = open(caminho, O_WRONLY);

    if (fd < 0) {
        perror("Erro ao abrir");
        return;
    }

    // Obtém o tamanho da mensagem a ser enviada.
    size_t tamanho = strlen(texto);

    // Transmite os caracteres para o dispositivo ou arquivo.
    ssize_t n = write(fd, texto, tamanho);

    // Verifica o resultado da operação.
    if (n < 0)
        perror("Erro na escrita");

    // Verifica se todos os caracteres foram enviados.
    else if ((size_t)n != tamanho)
        fprintf(stderr, "Escrita incompleta!\n");

    else
        printf("Operacao realizada com sucesso!\n");

    // Fecha o descritor após a operação.
    close(fd);
}

/*
  Função principal do programa.
 
  Responsável por:
  - Abrir o dispositivo /dev/fila.
  - Exibir o menu de operações.
  - Validar as opções selecionadas.
  - Solicitar operações ao módulo por meio de ioctl().
  - Realizar consultas e enviar comandos textuais.
 */
int main(void)
{
    int fd, opcao, senha;
    char entrada[64];

    // Abre o dispositivo para leitura e escrita.
    // O descritor será reutilizado nas operações ioctl().
    fd = open("/dev/fila", O_RDWR);

    if (fd < 0) {
        perror("Erro ao abrir dispositivo");
        return 1;
    }

    // Mantém o programa em execução até que o usuário escolha sair.
    while (1) {

        // Exibe as operações disponíveis.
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

        // Lê a opção selecionada pelo usuário.
        int leitura = ler_entrada(entrada, sizeof(entrada));

        // Encerra o programa caso a entrada tenha terminado.
        if (leitura == 0)
            break;

        // Ignora entradas que ultrapassaram o limite do buffer.
        if (leitura < 0)
            continue;

        /*
         * Converte a entrada textual para um número inteiro.
         *
         * strtol() permite identificar:
         * - Entradas que não possuem números.
         * - Valores fora do intervalo representável.
         * - Caracteres inválidos após o número.
         */
        char *fim;
        errno = 0;

        long valor = strtol(entrada, &fim, 10);

        // Verifica se a conversão foi válida e se a opção
        // está dentro do intervalo permitido (0 a 9).
        if (fim == entrada || errno == ERANGE ||
            valor < 0 || valor > 9) {

            printf("Opcao invalida!\n");
            continue;
        }

        // Ignora espaços em branco após o número.
        while (isspace((unsigned char)*fim))
            fim++;

        // Rejeita qualquer caractere restante.
        if (*fim != '\0') {
            printf("Opcao invalida!\n");
            continue;
        }

        // Converte o valor validado para inteiro.
        opcao = (int)valor;

        /*
         * Executa a operação correspondente à opção escolhida.
         */
        switch (opcao) {

            // Gera uma nova senha.
            case 1:

                // Envia o comando FILA_GERAR ao módulo.
                // O endereço de senha permite que o kernel
                // devolva o número gerado ao espaço de usuário.
                if (ioctl(fd, FILA_GERAR, &senha) < 0)
                    perror("Erro ao gerar senha");

                else
                    printf("Senha gerada: %03d\n", senha);

                break;

            // Chama a próxima senha da fila.
            case 2:

                // Solicita ao kernel a próxima senha para atendimento.
                // O resultado é devolvido pela variável senha.
                if (ioctl(fd, FILA_CHAMAR, &senha) < 0)
                    perror("Erro ao chamar senha");

                else
                    printf("Senha chamada: %03d\n", senha);

                break;

            // Finaliza o atendimento atual.
            case 3:

                // Envia o comando sem argumento adicional.
                if (ioctl(fd, FILA_FINALIZAR, (void *)0) < 0)
                    perror("Erro ao finalizar");

                else
                    printf("Atendimento finalizado!\n");

                break;

            // Limpa a fila de espera.
            case 4:

                // Solicita ao módulo a remoção das senhas da fila.
                if (ioctl(fd, FILA_LIMPAR, (void *)0) < 0)
                    perror("Erro ao limpar");

                else
                    printf("Fila de espera limpa!\n");

                break;

            // Consulta a quantidade de senhas aguardando.
            case 5:

                // O kernel escreve a quantidade no endereço recebido.
                if (ioctl(fd, FILA_TAMANHO, &senha) < 0)
                    perror("Erro na consulta");

                else
                    printf("Senhas aguardando: %d\n", senha);

                break;

            // Consulta o estado atual da fila.
            case 6:

                // Lê as informações disponibilizadas pelo dispositivo.
                consultar("/dev/fila");

                break;

            // Consulta as estatísticas do módulo.
            case 7:

                // Lê os dados disponibilizados pela interface /proc.
                consultar("/proc/fila");

                break;

            // Altera a capacidade máxima da fila.
            case 8:

                printf("Nova capacidade: ");

                // Lê o novo valor e envia seu conteúdo para /proc/fila.
                // O módulo é responsável por interpretar e validar
                // a capacidade recebida.
                if (ler_entrada(entrada, sizeof(entrada)) == 1)
                    enviar("/proc/fila", entrada);

                break;

            // Envia um comando textual diretamente ao dispositivo.
            case 9:

                printf("Comando (gerar, chamar, finalizar, limpar): ");

                // Lê o comando digitado e o transmite para /dev/fila.
                // A interpretação da mensagem fica sob responsabilidade
                // da implementação da operação write() no módulo.
                if (ler_entrada(entrada, sizeof(entrada)) == 1)
                    enviar("/dev/fila", entrada);

                break;

            // Encerra o programa.
            case 0:

                // Fecha o dispositivo antes de finalizar.
                close(fd);
                return 0;

            // Tratamento para opções não reconhecidas.
            default:

                printf("Opcao invalida!\n");
        }
    }

    // Fecha o dispositivo caso o programa termine por EOF.
    close(fd);

    return 0;
}
