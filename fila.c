
#include <linux/module.h>    // Estruturas e funções para criação de módulos do kernel
#include <linux/kernel.h>    // Funções e definições gerais do kernel
#include <linux/fs.h>        // Estruturas de arquivos e operações de dispositivos
#include <linux/miscdevice.h>// Registro de dispositivos misc
#include <linux/proc_fs.h>   // Criação e gerenciamento de arquivos em /proc
#include <linux/seq_file.h>  // Interface para leitura sequencial de informações
#include <linux/uaccess.h>   // Transferência de dados entre usuário e kernel
#include <linux/mutex.h>     // Mecanismos de exclusão mútua
#include <linux/init.h>      // Macros de inicialização e encerramento
#include <linux/string.h>    // Manipulação de strings
#include <linux/limits.h>    // Limites de tipos numéricos

#include "fila.h"            // Comandos ioctl e constantes compartilhadas

// Metadados do módulo
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Grupo de Sistemas Operacionais");
MODULE_DESCRIPTION("Gerenciador de fila de atendimento virtual");

// Vetor que armazena as senhas aguardando atendimento.
// A capacidade física máxima é definida por FILA_MAX.
static int fila[FILA_MAX];

// Índice da primeira posição ocupada da fila.
static int inicio = 0;

// Índice da próxima posição disponível para inserção.
static int fim = 0;

// Quantidade atual de senhas aguardando atendimento.
static int quantidade = 0;

// Limite lógico de senhas que podem ser armazenadas.
// Pode ser alterado pelo usuário através de /proc/fila.
static int capacidade = FILA_MAX;

// Número que será atribuído à próxima senha gerada.
static int proxima_senha = 1;

// Armazena a senha que está sendo atendida.
// Valor 0 indica que não existe atendimento em andamento.
static int senha_atual = 0;

// Quantidade total de senhas geradas.
static unsigned long total_geradas = 0;

// Quantidade total de atendimentos finalizados.
static unsigned long total_atendidas = 0;

// Quantidade de vezes que o dispositivo foi aberto.
static unsigned long total_aberturas = 0;

// Mutex utilizado para proteger o acesso às estruturas compartilhadas.
// Garante que apenas uma operação por vez modifique ou consulte
// os dados protegidos da fila.
static DEFINE_MUTEX(fila_mutex);


// Gera uma nova senha e adiciona ao final da fila.
static int gerar_senha(void)
{
    int senha;

    // Verifica se a quantidade atual atingiu a capacidade configurada.
    if (quantidade >= capacidade)
        return -ENOSPC;

    // Evita ultrapassar o limite de representação de um inteiro.
    if (proxima_senha == INT_MAX)
        return -EOVERFLOW;

    // Obtém o próximo número disponível e incrementa o contador.
    senha = proxima_senha++;

    // Insere a senha na posição indicada pelo índice fim.
    fila[fim] = senha;

    // Avança o índice de inserção.
    // O operador módulo faz o índice retornar ao início do vetor
    // quando alcança FILA_MAX, formando uma fila circular.
    fim = (fim + 1) % FILA_MAX;

    // Atualiza a quantidade de elementos armazenados.
    quantidade++;

    // Atualiza a estatística de senhas geradas.
    total_geradas++;

    // Retorna o número da senha criada.
    return senha;
}

// Retira a próxima senha da fila para iniciar um atendimento.
static int chamar_senha(void)
{
    // Impede iniciar outro atendimento enquanto existir um em andamento.
    if (senha_atual != 0)
        return -EBUSY;

    // Verifica se existem senhas aguardando atendimento.
    if (quantidade == 0)
        return -ENODATA;

    // Obtém a senha que está na primeira posição da fila.
    senha_atual = fila[inicio];

    // Avança o índice de remoção, respeitando a estrutura circular.
    inicio = (inicio + 1) % FILA_MAX;

    // Diminui a quantidade de senhas aguardando.
    quantidade--;

    // Retorna a senha que foi chamada.
    return senha_atual;
}

// Finaliza o atendimento da senha atual.
static int finalizar_atendimento(void)
{
    // Impede finalizar quando não existe atendimento em andamento.
    if (senha_atual == 0)
        return -EINVAL;

    // Libera o controle do atendimento atual.
    senha_atual = 0;

    // Atualiza a quantidade total de atendimentos concluídos.
    total_atendidas++;

    return 0;
}

// Remove todas as senhas que estão aguardando atendimento.
static void limpar_fila(void)
{
    // Reinicia os índices da fila circular.
    inicio = 0;
    fim = 0;

    // Indica que não existem elementos aguardando.
    quantidade = 0;
}
// Prepara as informações que serão disponibilizadas na leitura
// do dispositivo através da interface seq_file.
static int fila_show(struct seq_file *m, void *v)
{
    // Bloqueia o acesso às estruturas durante a consulta.
    mutex_lock(&fila_mutex);

    // Apresenta a quantidade de senhas aguardando atendimento.
    seq_printf(m, "Senhas aguardando: %d\n", quantidade);

    // Apresenta a senha que está sendo atendida.
    seq_printf(m, "Senha em atendimento: %d\n", senha_atual);

    // Apresenta a próxima senha da fila.
    // Caso não existam senhas aguardando, apresenta 0.
    seq_printf(m, "Proxima senha da fila: %d\n",
               quantidade > 0 ? fila[inicio] : 0);

    // Libera o acesso às estruturas compartilhadas.
    mutex_unlock(&fila_mutex);

    return 0;
}
// Executada quando um processo abre /dev/fila.
static int fila_open(struct inode *inode, struct file *file)
{
    int resultado;

    // Inicializa os dados privados do arquivo.
    file->private_data = NULL;

    // Configura a interface seq_file para utilizar fila_show().
    // Essa interface facilita a geração de conteúdo textual
    // que será disponibilizado através de read().
    resultado = single_open(file, fila_show, NULL);

    // Verifica se a configuração da interface foi realizada.
    if (resultado)
        return resultado;

    // Atualiza a estatística de aberturas do dispositivo.
    mutex_lock(&fila_mutex);
    total_aberturas++;
    mutex_unlock(&fila_mutex);

    // Configura o arquivo como não seekable.
    return nonseekable_open(inode, file);
}

// Executada quando o processo fecha o dispositivo.
static int fila_release(struct inode *inode, struct file *file)
{
    // Libera os recursos associados à interface single_open().
    return single_release(inode, file);
}
// Operação de leitura de /dev/fila.
static ssize_t fila_read(struct file *file, char __user *buf,
                         size_t count, loff_t *offset)
{
    // seq_read() transfere ao espaço de usuário os dados
    // produzidos pela função fila_show().
    return seq_read(file, buf, count, offset);
}

// Recebe comandos textuais enviados pelo espaço de usuário.
static ssize_t fila_write(struct file *file,
                          const char __user *buf,
                          size_t count, loff_t *offset)
{
    char comando[32];
    int resultado = 0;

    // Rejeita mensagens vazias ou maiores que o buffer disponível.
    // É necessário reservar um espaço para o caractere '\0'.
    if (count == 0 || count >= sizeof(comando))
        return -EINVAL;

    // Copia os dados enviados pelo processo para o espaço do kernel.
    // copy_from_user() retorna a quantidade de bytes que não conseguiu
    // copiar; qualquer valor diferente de zero indica falha.
    if (copy_from_user(comando, buf, count))
        return -EFAULT;

    // Impede que a mensagem contenha um terminador nulo interno.
    if (memchr(comando, '\0', count))
        return -EINVAL;

    // Adiciona o terminador nulo para transformar os dados em string.
    comando[count] = '\0';

    // Remove espaços e quebras de linha das extremidades.
    // memmove() reposiciona a string caso strim() tenha avançado
    // o ponteiro para remover espaços do início.
    memmove(comando, strim(comando), strlen(strim(comando)) + 1);

    // Protege as estruturas compartilhadas durante a execução
    // da operação solicitada.
    mutex_lock(&fila_mutex);

    // Identifica o comando recebido e executa a operação correspondente.
    if (strcmp(comando, "gerar") == 0)
        resultado = gerar_senha();

    else if (strcmp(comando, "chamar") == 0)
        resultado = chamar_senha();

    else if (strcmp(comando, "finalizar") == 0)
        resultado = finalizar_atendimento();

    else if (strcmp(comando, "limpar") == 0)
        limpar_fila();

    // Rejeita comandos que não foram reconhecidos.
    else
        resultado = -EINVAL;

    // Libera o mutex após a operação.
    mutex_unlock(&fila_mutex);

    // Retorna o erro caso a operação tenha falhado.
    if (resultado < 0)
        return resultado;

    // Retorna a quantidade de bytes recebidos quando a operação
    // foi executada com sucesso.
    return count;
}
// Recebe solicitações estruturadas do espaço de usuário.
// Diferentemente de write(), os comandos são identificados
// por constantes definidas em fila.h.
static long fila_ioctl(struct file *file,
                       unsigned int cmd,
                       unsigned long arg)
{
    int senha;
    long resultado = 0;

    // Converte o argumento recebido para um ponteiro de usuário.
    // Esse endereço será utilizado nas operações de transferência
    // de dados entre os dois espaços de execução.
    int __user *destino = (int __user *)arg;

    // Protege as operações da fila contra acessos concorrentes.
    mutex_lock(&fila_mutex);

    // Identifica qual operação foi solicitada pelo cliente.
    switch (cmd) {

        // Gera uma nova senha.
        case FILA_GERAR:

            // Executa a operação interna de geração.
            senha = gerar_senha();

            // Verifica se houve erro na geração.
            if (senha < 0)
                resultado = senha;

            // Transfere a senha gerada para o espaço de usuário.
            else if (copy_to_user(destino, &senha, sizeof(senha))) {

                // Caso a transferência falhe, desfaz a inserção
                // realizada anteriormente.
                // Retorna o índice fim para a posição anterior.
                fim = (fim + FILA_MAX - 1) % FILA_MAX;

                // Restaura a quantidade de elementos.
                quantidade--;

                // Restaura o próximo número de senha.
                proxima_senha--;

                // Desfaz a atualização da estatística.
                total_geradas--;

                resultado = -EFAULT;
            }
            break;

        // Chama a próxima senha para atendimento.
        case FILA_CHAMAR:

            // Executa a retirada da próxima senha.
            senha = chamar_senha();

            // Verifica se a chamada falhou.
            if (senha < 0)
                resultado = senha;

            // Devolve a senha chamada ao espaço de usuário.
            else if (copy_to_user(destino, &senha, sizeof(senha))) {

                // Se a transferência falhar, desfaz a remoção.
                // Retorna o índice inicio para a posição anterior.
                inicio = (inicio + FILA_MAX - 1) % FILA_MAX;

                // Restaura a quantidade de senhas aguardando.
                quantidade++;

                // Desfaz o início do atendimento.
                senha_atual = 0;

                resultado = -EFAULT;
            }
            break;

        // Finaliza o atendimento atual.
        case FILA_FINALIZAR:

            // Executa a função responsável pela finalização.
            // Não existe necessidade de devolver dados ao usuário.
            resultado = finalizar_atendimento();

            break;

        // Limpa todas as senhas em espera.
        case FILA_LIMPAR:

            // Reinicia os índices e a quantidade da fila.
            limpar_fila();

            break;

        // Consulta a quantidade de senhas aguardando.
        case FILA_TAMANHO:

            // Copia a quantidade atual para o endereço fornecido
            // pelo processo no espaço de usuário.
            if (copy_to_user(destino, &quantidade, sizeof(quantidade)))
                resultado = -EFAULT;

            break;

        // Trata comandos ioctl desconhecidos.
        default:

            resultado = -ENOTTY;

            break;
    }

    // Libera o acesso às estruturas compartilhadas.
    mutex_unlock(&fila_mutex);

    // Retorna o resultado da operação ao processo solicitante.
    return resultado;
}
// Gera o conteúdo textual que será disponibilizado em /proc/fila.
// Essa interface apresenta configurações e estatísticas do módulo.
static int fila_proc_show(struct seq_file *m, void *v)
{
    // Protege os dados durante a consulta.
    mutex_lock(&fila_mutex);

    // Apresenta a capacidade máxima configurada.
    seq_printf(m, "Capacidade: %d\n", capacidade);

    // Apresenta a quantidade atual de senhas aguardando.
    seq_printf(m, "Senhas aguardando: %d\n", quantidade);

    // Apresenta a senha em atendimento.
    seq_printf(m, "Senha em atendimento: %d\n", senha_atual);

    // Apresenta o total de senhas geradas.
    seq_printf(m, "Total geradas: %lu\n", total_geradas);

    // Apresenta o total de atendimentos finalizados.
    seq_printf(m, "Total atendidas: %lu\n", total_atendidas);

    // Apresenta quantas vezes /dev/fila foi aberto.
    seq_printf(m, "Total aberturas: %lu\n", total_aberturas);

    // Libera o mutex após a consulta.
    mutex_unlock(&fila_mutex);

    return 0;
}

// Executada quando um processo abre /proc/fila.
static int fila_proc_open(struct inode *inode,
                          struct file *file)
{
    // Configura a interface seq_file para utilizar fila_proc_show().
    // Assim, as informações serão disponibilizadas através de read().
    return single_open(file, fila_proc_show, NULL);
}

// Recebe uma nova capacidade enviada pelo espaço de usuário.
static ssize_t fila_proc_write(struct file *file,
                               const char __user *buf,
                               size_t count, loff_t *offset)
{
    char entrada[32];
    int nova_capacidade;

    // Rejeita entradas vazias ou que ultrapassem o buffer.
    if (count == 0 || count >= sizeof(entrada))
        return -EINVAL;

    // Copia o conteúdo enviado pelo usuário para o kernel.
    if (copy_from_user(entrada, buf, count))
        return -EFAULT;

    // Rejeita caracteres nulos dentro da entrada.
    if (memchr(entrada, '\0', count))
        return -EINVAL;

    // Finaliza a string com o caractere terminador.
    entrada[count] = '\0';

    // Remove espaços e quebras de linha e converte o conteúdo
    // textual para um número inteiro.
    // Retorna erro caso a conversão não seja válida.
    if (kstrtoint(strim(entrada), 10, &nova_capacidade))
        return -EINVAL;

    // Garante que a capacidade esteja dentro dos limites permitidos.
    if (nova_capacidade < 1 || nova_capacidade > FILA_MAX)
        return -EINVAL;

    // Protege a alteração da capacidade e a consulta da quantidade.
    mutex_lock(&fila_mutex);

    // Impede reduzir a capacidade para um valor menor que
    // a quantidade de senhas que já estão aguardando.
    if (nova_capacidade < quantidade) {
        mutex_unlock(&fila_mutex);
        return -EBUSY;
    }

    // Atualiza a capacidade lógica da fila.
    capacidade = nova_capacidade;

    // Libera o acesso às estruturas compartilhadas.
    mutex_unlock(&fila_mutex);

    // Retorna a quantidade de bytes recebidos.
    return count;
}
// Associa as funções de abertura, leitura, escrita e fechamento
// às operações disponibilizadas pelo arquivo /proc/fila.
static const struct proc_ops fila_proc_ops = {
    .proc_open = fila_proc_open,
    .proc_read = seq_read,
    .proc_write = fila_proc_write,
    .proc_lseek = seq_lseek,
    .proc_release = single_release,
};

// Associa as operações disponibilizadas pelo dispositivo.
// O kernel utiliza essa estrutura para identificar qual função
// executar quando o processo realizar uma chamada de sistema.
static const struct file_operations fila_fops = {
    .owner = THIS_MODULE,          // Impede descarregar o módulo enquanto estiver em uso.
    .open = fila_open,             // Função executada ao abrir o dispositivo.
    .release = fila_release,       // Função executada ao fechar o dispositivo.
    .read = fila_read,             // Função executada em operações de leitura.
    .write = fila_write,           // Função executada em operações de escrita.
    .unlocked_ioctl = fila_ioctl,  // Função executada em chamadas ioctl().
};

// Define as características do dispositivo /dev/fila.
static struct miscdevice fila_device = {
    .minor = MISC_DYNAMIC_MINOR,  // Solicita ao kernel um número minor dinâmico.
    .name = "fila",               // Nome utilizado para criar /dev/fila.
    .fops = &fila_fops,           // Associa as operações implementadas acima.
    .mode = 0660,                 // Permissões: proprietário e grupo podem ler/escrever.
};

// Executada quando o módulo é carregado no kernel.
static int __init fila_init(void)
{
    int resultado;

    // Registra o dispositivo misc no kernel.
    // Após o registro, o dispositivo fica disponível como /dev/fila.
    resultado = misc_register(&fila_device);

    // Interrompe a inicialização caso o registro falhe.
    if (resultado < 0)
        return resultado;

    // Cria o arquivo /proc/fila com permissões 0644.
    // Esse arquivo disponibiliza estatísticas e permite alterar
    // a capacidade da fila.
    if (!proc_create("fila", 0644, NULL, &fila_proc_ops)) {

        // Se a criação de /proc/fila falhar, desfaz o registro
        // do dispositivo para não deixar recursos parcialmente ativos.
        misc_deregister(&fila_device);

        return -ENOMEM;
    }

    // Registra uma mensagem no log do kernel.
    pr_info("Fila: modulo carregado com sucesso\n");

    return 0;
}
// Executada quando o módulo é removido do kernel.
static void __exit fila_exit(void)
{
    // Remove a interface /proc/fila.
    remove_proc_entry("fila", NULL);

    // Desregistra o dispositivo misc, removendo /dev/fila.
    misc_deregister(&fila_device);

    // Registra uma mensagem de encerramento no log do kernel.
    pr_info("Fila: modulo removido com sucesso\n");
}

// Registra as funções de inicialização e encerramento do módulo.
module_init(fila_init);
module_exit(fila_exit);
