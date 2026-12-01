#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/uaccess.h>
#include <linux/mutex.h>
#include <linux/init.h>
#include <linux/string.h>
#include <linux/limits.h>

#include "fila.h"

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Grupo de Sistemas Operacionais");
MODULE_DESCRIPTION("Gerenciador de fila de atendimento virtual");

// Controle da fila
static int fila[FILA_MAX];
static int inicio = 0;
static int fim = 0;
static int quantidade = 0;
static int capacidade = FILA_MAX;

// Controle de senhas
static int proxima_senha = 1;
static int senha_atual = 0;

// Estatisticas
static unsigned long total_geradas = 0;
static unsigned long total_atendidas = 0;
static unsigned long total_aberturas = 0;

// Controle de concorrencia
static DEFINE_MUTEX(fila_mutex);

// Gera uma nova senha
static int gerar_senha(void)
{
    int senha;

    if (quantidade >= capacidade)
        return -ENOSPC;

    if (proxima_senha == INT_MAX)
        return -EOVERFLOW;

    senha = proxima_senha++;

    fila[fim] = senha;
    fim = (fim + 1) % FILA_MAX;
    quantidade++;
    total_geradas++;

    return senha;
}

// Chama a proxima senha
static int chamar_senha(void)
{
    if (senha_atual != 0)
        return -EBUSY;

    if (quantidade == 0)
        return -ENODATA;

    senha_atual = fila[inicio];
    inicio = (inicio + 1) % FILA_MAX;
    quantidade--;

    return senha_atual;
}

// Finaliza o atendimento
static int finalizar_atendimento(void)
{
    if (senha_atual == 0)
        return -EINVAL;

    senha_atual = 0;
    total_atendidas++;

    return 0;
}

// Limpa as senhas em espera
static void limpar_fila(void)
{
    inicio = 0;
    fim = 0;
    quantidade = 0;
}

static int fila_show(struct seq_file *m, void *v)
{
    mutex_lock(&fila_mutex);

    seq_printf(m, "Senhas aguardando: %d\n", quantidade);
    seq_printf(m, "Senha em atendimento: %d\n", senha_atual);
    seq_printf(m, "Proxima senha da fila: %d\n",
               quantidade > 0 ? fila[inicio] : 0);

    mutex_unlock(&fila_mutex);

    return 0;
}

// Abre o dispositivo
static int fila_open(struct inode *inode, struct file *file)
{
    int resultado;
    file->private_data = NULL;
    resultado = single_open(file, fila_show, NULL);

    if (resultado)
        return resultado;

    mutex_lock(&fila_mutex);
    total_aberturas++;
    mutex_unlock(&fila_mutex);

    return nonseekable_open(inode, file);
}

// Fecha o dispositivo
static int fila_release(struct inode *inode, struct file *file)
{
    return single_release(inode, file);
}

// Consulta a fila
static ssize_t fila_read(struct file *file, char __user *buf,
                         size_t count, loff_t *offset)
{
    return seq_read(file, buf, count, offset);
}

// Recebe comandos do usuario
static ssize_t fila_write(struct file *file,
                          const char __user *buf,
                          size_t count, loff_t *offset)
{
    char comando[32];
    int resultado = 0;

    if (count == 0 || count >= sizeof(comando))
        return -EINVAL;

    if (copy_from_user(comando, buf, count))
        return -EFAULT;

    if (memchr(comando, '\0', count))
        return -EINVAL;

    comando[count] = '\0';
    memmove(comando, strim(comando), strlen(strim(comando)) + 1);

    mutex_lock(&fila_mutex);

    if (strcmp(comando, "gerar") == 0)
        resultado = gerar_senha();
    else if (strcmp(comando, "chamar") == 0)
        resultado = chamar_senha();
    else if (strcmp(comando, "finalizar") == 0)
        resultado = finalizar_atendimento();
    else if (strcmp(comando, "limpar") == 0)
        limpar_fila();
    else
        resultado = -EINVAL;

    mutex_unlock(&fila_mutex);

    if (resultado < 0)
        return resultado;

    return count;
}

static long fila_ioctl(struct file *file,
                       unsigned int cmd,
                       unsigned long arg)
{
    int senha;
    long resultado = 0;
    int __user *destino = (int __user *)arg;

    mutex_lock(&fila_mutex);

    switch (cmd) {

        case FILA_GERAR:
            senha = gerar_senha();

            if (senha < 0)
                resultado = senha;
            else if (copy_to_user(destino, &senha, sizeof(senha))) {
                fim = (fim + FILA_MAX - 1) % FILA_MAX;
                quantidade--;
                proxima_senha--;
                total_geradas--;
                resultado = -EFAULT;
            }
            break;

        case FILA_CHAMAR:
            senha = chamar_senha();

            if (senha < 0)
                resultado = senha;
            else if (copy_to_user(destino, &senha, sizeof(senha))) {
                inicio = (inicio + FILA_MAX - 1) % FILA_MAX;
                quantidade++;
                senha_atual = 0;
                resultado = -EFAULT;
            }
            break;

        case FILA_FINALIZAR:
            resultado = finalizar_atendimento();
            break;

        case FILA_LIMPAR:
            limpar_fila();
            break;

        case FILA_TAMANHO:
            if (copy_to_user(destino, &quantidade, sizeof(quantidade)))
                resultado = -EFAULT;
            break;

        default:
            resultado = -ENOTTY;
            break;
    }

    mutex_unlock(&fila_mutex);

    return resultado;
}

// Exibe configuracoes e estatisticas
static int fila_proc_show(struct seq_file *m, void *v)
{
    mutex_lock(&fila_mutex);

    seq_printf(m, "Capacidade: %d\n", capacidade);
    seq_printf(m, "Senhas aguardando: %d\n", quantidade);
    seq_printf(m, "Senha em atendimento: %d\n", senha_atual);
    seq_printf(m, "Total geradas: %lu\n", total_geradas);
    seq_printf(m, "Total atendidas: %lu\n", total_atendidas);
    seq_printf(m, "Total aberturas: %lu\n", total_aberturas);

    mutex_unlock(&fila_mutex);

    return 0;
}

// Abre a interface proc
static int fila_proc_open(struct inode *inode,
                          struct file *file)
{
    return single_open(file, fila_proc_show, NULL);
}

// Altera a capacidade da fila
static ssize_t fila_proc_write(struct file *file,
                               const char __user *buf,
                               size_t count, loff_t *offset)
{
    char entrada[32];
    int nova_capacidade;

    if (count == 0 || count >= sizeof(entrada))
        return -EINVAL;

    if (copy_from_user(entrada, buf, count))
        return -EFAULT;

    if (memchr(entrada, '\0', count))
        return -EINVAL;

    entrada[count] = '\0';

    if (kstrtoint(strim(entrada), 10, &nova_capacidade))
        return -EINVAL;

    if (nova_capacidade < 1 || nova_capacidade > FILA_MAX)
        return -EINVAL;

    mutex_lock(&fila_mutex);

    if (nova_capacidade < quantidade) {
        mutex_unlock(&fila_mutex);
        return -EBUSY;
    }

    capacidade = nova_capacidade;

    mutex_unlock(&fila_mutex);

    return count;
}

// Operacoes da interface proc
static const struct proc_ops fila_proc_ops = {
    .proc_open = fila_proc_open,
    .proc_read = seq_read,
    .proc_write = fila_proc_write,
    .proc_lseek = seq_lseek,
    .proc_release = single_release,
};

// Operacoes do dispositivo
static const struct file_operations fila_fops = {
    .owner = THIS_MODULE,
    .open = fila_open,
    .release = fila_release,
    .read = fila_read,
    .write = fila_write,
    .unlocked_ioctl = fila_ioctl,
};

// Configuracao do dispositivo
static struct miscdevice fila_device = {
    .minor = MISC_DYNAMIC_MINOR,
    .name = "fila",
    .fops = &fila_fops,
    .mode = 0660,
};

// Inicializacao do modulo
static int __init fila_init(void)
{
    int resultado;

    resultado = misc_register(&fila_device);

    if (resultado < 0)
        return resultado;

    if (!proc_create("fila", 0644, NULL, &fila_proc_ops)) {
        misc_deregister(&fila_device);
        return -ENOMEM;
    }

    pr_info("Fila: modulo carregado com sucesso\n");

    return 0;
}

// Encerramento do modulo
static void __exit fila_exit(void)
{
    remove_proc_entry("fila", NULL);
    misc_deregister(&fila_device);

    pr_info("Fila: modulo removido com sucesso\n");
}

module_init(fila_init);
module_exit(fila_exit);
