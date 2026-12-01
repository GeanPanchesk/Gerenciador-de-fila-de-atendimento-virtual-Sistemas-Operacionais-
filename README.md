
# Gerenciador de Fila de Atendimento Virtual

Trabalho final da disciplina de Sistemas Operacionais.

## Integrantes

- Otavio Pasqual RA:2707322
- Gean Antunes RA:2727498

## Objetivo

Desenvolver um dispositivo virtual no kernel Linux,
utilizando a linguagem C, para simular um sistema de
gerenciamento de filas de atendimento.

## Funcionalidades

- Geração de senhas.
- Chamada de senhas em ordem FIFO.
- Finalização de atendimentos.
- Limpeza da fila de espera.
- Consulta do estado da fila.
- Configuração da capacidade da fila.
- Consulta de estatísticas.
- Controle de acessos concorrentes utilizando mutex.
- Tratamento de erros e validação de parâmetros.

## Regras de funcionamento

- A capacidade da fila pode variar de 1 a 100 senhas.
- A capacidade inicial é de 100 senhas.
- Apenas um atendimento pode ocorrer por vez.
- As senhas são chamadas em ordem de chegada.
- A limpeza da fila não cancela o atendimento atual.
- A capacidade não pode ser reduzida abaixo da
  quantidade de senhas aguardando.

## Estrutura do projeto

- fila.c: implementação do módulo do kernel.
- fila.h: definições compartilhadas e comandos ioctl.
- cliente.c: programa de interação com o dispositivo.
- Makefile: automatização da compilação.
- README.md: documentação do projeto.

## Requisitos

- Sistema operacional Linux.
- GCC.
- Make.
- Linux Headers compatíveis com o kernel em execução.

## Instalação das dependências

```bash
sudo apt update
sudo apt install build-essential linux-headers-$(uname -r)
```

## Compilação

```bash
make
```

A compilação gera o módulo fila.ko e o executável cliente.

## Carregamento do módulo

```bash
sudo insmod fila.ko
```

## Execução do programa cliente

```bash
sudo ./cliente
```

O programa apresenta um menu para interação com
o dispositivo virtual.

## Interface do dispositivo

O dispositivo utiliza o arquivo /dev/fila para
receber comandos e fornecer informações.

Gerar senha:

```bash
echo gerar | sudo tee /dev/fila
```

Chamar senha:

```bash
echo chamar | sudo tee /dev/fila
```

Consultar estado da fila:

```bash
sudo cat /dev/fila
```

Finalizar atendimento:

```bash
echo finalizar | sudo tee /dev/fila
```

Limpar fila de espera:

```bash
echo limpar | sudo tee /dev/fila
```

## Interface de configuração

A interface /proc/fila permite consultar estatísticas
e modificar a capacidade da fila.

Consulta:

```bash
cat /proc/fila
```

Alteração da capacidade:

```bash
echo 50 | sudo tee /proc/fila
```

## Comandos ioctl

- FILA_GERAR: gera uma nova senha.
- FILA_CHAMAR: chama a próxima senha.
- FILA_FINALIZAR: finaliza o atendimento.
- FILA_LIMPAR: limpa a fila de espera.
- FILA_TAMANHO: consulta o tamanho da fila.

## Sincronização

O módulo utiliza mutex para garantir a exclusão mútua
e evitar condições de corrida durante o acesso aos
dados compartilhados.

## Estatísticas

- Total de senhas geradas.
- Total de atendimentos finalizados.
- Total de aberturas do dispositivo.

## Permissões

O dispositivo /dev/fila possui permissões 0660.
A interface /proc/fila possui permissões 0644.

Os comandos de administração utilizam sudo para
garantir as permissões necessárias.

## Remoção do módulo

Feche o programa cliente antes de remover o módulo.

```bash
sudo rmmod fila
```

## Limpeza dos arquivos de compilação

```bash
make clean
```
