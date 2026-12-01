#Gerenciador de Atendimento Virtual
##Sobre o projeto

Este projeto consiste no desenvolvimento de um módulo carregável do kernel Linux (Loadable Kernel Module – LKM), implementado em linguagem C, com o objetivo de criar um dispositivo virtual para gerenciamento de atendimentos.

O sistema permitirá cadastrar, consultar, chamar e finalizar atendimentos por meio de uma aplicação em espaço de usuário.

A comunicação entre a aplicação e o módulo será realizada por meio das interfaces /proc e /dev.

##Objetivos
Desenvolver um módulo carregável para o kernel Linux utilizando a linguagem C.
Criar uma interface /proc para configuração e consulta dos parâmetros do dispositivo.
Disponibilizar um arquivo de dispositivo em /dev para comunicação com aplicações em espaço de usuário.
Implementar as operações open(), release(), read() e write().
Implementar pelo menos três comandos ioctl para controle do dispositivo.
Desenvolver uma aplicação em C para interação com o dispositivo.
Implementar uma estrutura de dados para armazenamento e gerenciamento dos atendimentos.
Garantir a consistência dos dados em acessos concorrentes.
Implementar validação dos parâmetros recebidos e tratamento de erros.
Disponibilizar estatísticas de utilização do dispositivo.
Garantir a liberação dos recursos alocados durante a finalização do módulo.
Funcionalidades

##O Gerenciador de Atendimento Virtual contará com as seguintes funcionalidades:

Cadastro de novos atendimentos.
Consulta dos atendimentos registrados.
Organização da fila de atendimento.
Chamada do próximo atendimento.
Finalização de atendimentos.
Consulta dos parâmetros do dispositivo.
Visualização de estatísticas de utilização.
Arquitetura do projeto

##O projeto será dividido em duas partes principais: Kernel Space e User Space.

###Kernel Space

Responsável pelo funcionamento interno do dispositivo virtual.

Implementação do módulo carregável do kernel Linux.
Definição das estruturas de dados dos atendimentos.
Implementação da fila de atendimento.
Criação da interface /proc.
Criação do dispositivo em /dev.
Implementação das operações open(), release(), read() e write().
Implementação dos comandos ioctl.
Controle de concorrência e sincronização dos dados.
Validação dos parâmetros recebidos.
Gerenciamento de memória e liberação de recursos.

###User Space

Responsável pela interação com o dispositivo.

Desenvolvimento de uma aplicação em C.
Comunicação com o dispositivo por meio de /dev.
Cadastro de atendimentos.
Consulta da fila.
Chamada do próximo atendimento.
Finalização de atendimentos.
Consulta das estatísticas do sistema.

##Estrutura de dados

O dispositivo utilizará estruturas de dados para armazenar e organizar os atendimentos.

As estruturas serão responsáveis por representar os atendimentos e controlar a fila utilizada pelo gerenciador.

Serão implementados mecanismos para:

Armazenar os atendimentos.
Identificar os atendimentos.
Organizar a fila.
Inserir e finalizar atendimentos.
Consultar os atendimentos pendentes.

##Interfaces do dispositivo

###Arquivo /dev

O dispositivo será disponibilizado em:

/dev/gerenciador_atendimento

Essa interface permitirá que aplicações em espaço de usuário realizem operações de leitura, escrita e controle do dispositivo.

###Interface /proc

As informações e configurações do dispositivo serão disponibilizadas em:

/proc/gerenciador_atendimento

Por meio dessa interface, será possível consultar e configurar os parâmetros do dispositivo, além de visualizar suas estatísticas.

##Operações do dispositivo

Serão implementadas as seguintes operações:

Operação	Descrição
open()	Abre o dispositivo para interação.
release()	Fecha o dispositivo.
read()	Permite consultar informações dos atendimentos.
write()	Permite enviar dados para cadastro ou atualização.

##Comandos IOCTL

Serão implementados pelo menos três comandos ioctl para controlar as operações do Gerenciador de Atendimento Virtual.

Comando	Descrição
IOCTL_ADICIONAR	Adiciona um novo atendimento à fila.
IOCTL_PROXIMO	Chama o próximo atendimento disponível.
IOCTL_FINALIZAR	Finaliza um atendimento.

##Aplicação em C

Será desenvolvida uma aplicação em C para permitir que o usuário interaja com o dispositivo por meio do arquivo /dev/gerenciador_atendimento.

A aplicação contará com um menu interativo com as seguintes opções:

Cadastrar atendimento.
Chamar próximo atendimento.
Consultar fila.
Finalizar atendimento.
Consultar estatísticas.
Sair.

A comunicação será realizada utilizando as operações do dispositivo e os comandos ioctl implementados pelo módulo.

##Segurança e consistência dos dados

Para garantir o funcionamento correto do dispositivo, serão utilizados mecanismos de sincronização para controlar acessos simultâneos às estruturas de dados.

Serão implementadas as seguintes medidas:

Proteção das estruturas de dados compartilhadas.
Sincronização das operações de cadastro, chamada e finalização.
Controle de concorrência.
Validação dos parâmetros recebidos.
Tratamento de erros nas operações.
Verificação dos limites dos dados recebidos.
Gerenciamento adequado de memória.

##Estatísticas de utilização

O dispositivo disponibilizará informações sobre sua utilização, incluindo:

Quantidade de atendimentos cadastrados.
Quantidade de atendimentos concluídos.
Quantidade de atendimentos pendentes.
Quantidade de atendimentos chamados.
Quantidade de operações realizadas.

As estatísticas serão disponibilizadas por meio da interface /proc.

##Testes

Serão realizados testes para verificar o funcionamento do módulo e a comunicação com a aplicação em espaço de usuário.

Os testes contemplarão:

Compilação e carregamento do módulo.
Criação e acesso ao dispositivo.
Operações de leitura e escrita.
Execução dos comandos ioctl.
Cadastro, consulta, chamada e finalização de atendimentos.
Validação de parâmetros inválidos.
Testes com fila cheia e vazia.
Acessos simultâneos ao dispositivo.
Consulta das estatísticas.
Remoção do módulo e liberação dos recursos.

##Tecnologias utilizadas

Linguagem C.
Sistema operacional Linux.
Kernel Linux.
GCC.
Makefile.
Interface /proc.
Interface /dev.
Chamadas de sistema.
Comandos ioctl.
Mecanismos de sincronização do kernel.

##Estrutura do projeto

text
gerenciador-atendimento/
│
├── driver/
│   ├── gerenciador_atendimento.c
│   ├── gerenciador_atendimento.h
│   └── Makefile
│
├── user/
│   ├── cliente.c
│   ├── gerenciador_atendimento_ioctl.h
│   └── Makefile
│
├── README.md
└── .gitignore

##Compilação e execução
1. Compilar o módulo
bash
cd driver
make

2. Carregar o módulo no kernel
bash
sudo insmod gerenciador_atendimento.ko

3. Verificar se o módulo foi carregado
bash
lsmod | grep gerenciador_atendimento

4. Verificar as interfaces
bash
ls -l /dev/gerenciador_atendimento
cat /proc/gerenciador_atendimento

5. Compilar a aplicação em C
bash
cd user
make

6. Executar a aplicação
bash
sudo ./cliente

7. Remover o módulo

Após encerrar a aplicação e liberar o dispositivo:

bash
sudo rmmod gerenciador_atendimento

##Considerações finais

O Gerenciador de Atendimento Virtual tem como finalidade aplicar conceitos de desenvolvimento de módulos para o kernel Linux e comunicação entre kernel space e user space.

Por meio da implementação do dispositivo virtual, serão trabalhados conceitos de gerenciamento de dispositivos, estruturas de dados, operações de entrada e saída, chamadas ioctl, sincronização de dados e gerenciamento de recursos.

O projeto permitirá compreender melhor o funcionamento interno do Linux e a comunicação entre aplicações e módulos do kernel.
