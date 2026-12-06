#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_CLIENTES 100
#define ARQUIVO "clientes.txt"

typedef struct {
    int id;
    char nome[100];
    char telefone[30];
    char email[100];
} Cliente;

Cliente clientes[MAX_CLIENTES];
int total = 0;

/* Le uma linha inteira, inclusive nomes com espacos. */
int lerLinha(const char *mensagem, char *texto, int tamanho) {
    int c;
    char *fim;
    printf("%s", mensagem);
    if (fgets(texto, tamanho, stdin) == NULL) return 0;
    fim = strchr(texto, '\n');
    if (fim != NULL) {
        *fim = '\0';
    } else {
        c = getchar();
        if (c != '\n' && c != EOF) {
            while ((c = getchar()) != '\n' && c != EOF) {}
            printf("Entrada muito longa. Tente novamente.\n");
            texto[0] = '\0';
        }
    }
    return 1;
}

/* Le um numero inteiro e rejeita entradas invalidas. */
int lerNumero(const char *mensagem, int *numero) {
    char linha[64], extra;
    while (lerLinha(mensagem, linha, sizeof(linha))) {
        if (sscanf(linha, "%d %c", numero, &extra) == 1) return 1;
        printf("Digite um numero inteiro valido.\n");
    }
    return 0;
}

/* O caractere | separa os campos no arquivo de texto. */
int lerCampo(const char *mensagem, char *texto, int tamanho) {
    int i, preenchido;
    while (lerLinha(mensagem, texto, tamanho)) {
        preenchido = 0;
        for (i = 0; texto[i] != '\0'; i++) {
            if (!isspace((unsigned char)texto[i])) preenchido = 1;
        }
        if (preenchido && strchr(texto, '|') == NULL) return 1;
        printf("Preencha o campo e nao utilize o caractere |.\n");
    }
    return 0;
}

/* Salva todos os registros. Retorna 1 em caso de sucesso. */
int salvarClientes(void) {
    FILE *arquivo = fopen("clientes.tmp", "w");
    int i, ok = 1;
    if (arquivo == NULL) {
        printf("Erro ao abrir o arquivo temporario.\n");
        return 0;
    }
    for (i = 0; i < total; i++) {
        if (fprintf(arquivo, "%d|%s|%s|%s\n", clientes[i].id,
                    clientes[i].nome, clientes[i].telefone, clientes[i].email) < 0) {
            ok = 0;
            break;
        }
    }
    if (fclose(arquivo) != 0) ok = 0;
    if (!ok) {
        remove("clientes.tmp");
        printf("Erro ao gravar os dados.\n");
        return 0;
    }
    /* Preserva o arquivo anterior ate a nova gravacao estar pronta. */
    remove("clientes.bak");
    if (rename(ARQUIVO, "clientes.bak") != 0) {
        FILE *anterior = fopen(ARQUIVO, "r");
        if (anterior != NULL) {
            fclose(anterior);
            remove("clientes.tmp");
            printf("Erro ao substituir o arquivo de dados.\n");
            return 0;
        }
    }
    if (rename("clientes.tmp", ARQUIVO) != 0) {
        rename("clientes.bak", ARQUIVO);
        remove("clientes.tmp");
        printf("Erro ao salvar o arquivo final.\n");
        return 0;
    }
    remove("clientes.bak");
    return 1;
}

/* Carrega os dados existentes quando o programa inicia. */
void carregarClientes(void) {
    FILE *arquivo = fopen(ARQUIVO, "r");
    char linha[350];
    Cliente c;
    if (arquivo == NULL) {
        /* Na primeira execucao ainda nao existe arquivo de dados. */
        return;
    }
    while (total < MAX_CLIENTES && fgets(linha, sizeof(linha), arquivo)) {
        linha[strcspn(linha, "\r\n")] = '\0';
        if (sscanf(linha, "%d|%99[^|]|%29[^|]|%99[^|]", &c.id,
                   c.nome, c.telefone, c.email) == 4) {
            clientes[total++] = c;
        }
    }
    fclose(arquivo);
}

/* Procura a posicao de um cliente no vetor pelo ID. */
int localizarCliente(int id) {
    int i;
    for (i = 0; i < total; i++) {
        if (clientes[i].id == id) return i;
    }
    return -1;
}

int gerarId(void) {
    int i, maior = 0;
    for (i = 0; i < total; i++) {
        if (clientes[i].id > maior) maior = clientes[i].id;
    }
    return maior + 1;
}

void mostrarCliente(Cliente c) {
    printf("ID: %d\nNome: %s\nTelefone: %s\nE-mail: %s\n",
           c.id, c.nome, c.telefone, c.email);
    printf("--------------------------------\n");
}

int preencherCliente(Cliente *c) {
    return lerCampo("Nome: ", c->nome, sizeof(c->nome)) &&
           lerCampo("Telefone: ", c->telefone, sizeof(c->telefone)) &&
           lerCampo("E-mail: ", c->email, sizeof(c->email));
}

void cadastrarCliente(void) {
    Cliente c;
    if (total >= MAX_CLIENTES) {
        printf("Limite de cadastros atingido.\n");
        return;
    }
    c.id = gerarId();
    if (!preencherCliente(&c)) return;
    clientes[total++] = c;
    if (salvarClientes()) {
        printf("Cliente cadastrado com sucesso! ID: %d\n", c.id);
    } else {
        total--;
    }
}

void listarClientes(void) {
    int i;
    if (total == 0) {
        printf("Nenhum cliente cadastrado.\n");
        return;
    }
    for (i = 0; i < total; i++) mostrarCliente(clientes[i]);
    printf("Total de clientes: %d\n", total);
}

void buscarCliente(void) {
    int id, posicao;
    if (!lerNumero("Digite o ID: ", &id)) return;
    posicao = localizarCliente(id);
    if (posicao == -1) printf("Cliente nao encontrado.\n");
    else mostrarCliente(clientes[posicao]);
}

void editarCliente(void) {
    int id, posicao;
    Cliente antigo, novo;
    if (!lerNumero("Digite o ID que deseja editar: ", &id)) return;
    posicao = localizarCliente(id);
    if (posicao == -1) {
        printf("Cliente nao encontrado.\n");
        return;
    }
    antigo = clientes[posicao];
    novo = antigo;
    printf("Dados atuais:\n");
    mostrarCliente(antigo);
    printf("Digite os novos dados:\n");
    if (!preencherCliente(&novo)) return;
    clientes[posicao] = novo;
    if (salvarClientes()) printf("Cliente atualizado com sucesso!\n");
    else clientes[posicao] = antigo;
}

void excluirCliente(void) {
    int id, posicao, i;
    Cliente antigo;
    char resposta[10];
    if (!lerNumero("Digite o ID que deseja excluir: ", &id)) return;
    posicao = localizarCliente(id);
    if (posicao == -1) {
        printf("Cliente nao encontrado.\n");
        return;
    }
    mostrarCliente(clientes[posicao]);
    if (!lerLinha("Confirma exclusao? (s/n): ", resposta, sizeof(resposta))) return;
    if (strcmp(resposta, "s") != 0 && strcmp(resposta, "S") != 0) {
        printf("Exclusao cancelada.\n");
        return;
    }
    antigo = clientes[posicao];
    for (i = posicao; i < total - 1; i++) clientes[i] = clientes[i + 1];
    total--;
    if (salvarClientes()) printf("Cliente excluido com sucesso!\n");
    else {
        for (i = total; i > posicao; i--) clientes[i] = clientes[i - 1];
        clientes[posicao] = antigo;
        total++;
    }
}

int main(void) {
    int opcao;
    carregarClientes();
    do {
        printf("\n================================\n");
        printf("      SISTEMA DE CADASTRO\n");
        printf("================================\n");
        printf("[1] Cadastrar cliente\n[2] Listar clientes\n");
        printf("[3] Buscar cliente\n[4] Editar cliente\n");
        printf("[5] Excluir cliente\n[0] Sair\n");
        printf("================================\n");
        if (!lerNumero("Escolha uma opcao: ", &opcao)) break;
        printf("\n");
        switch (opcao) {
            case 1: cadastrarCliente(); break;
            case 2: listarClientes(); break;
            case 3: buscarCliente(); break;
            case 4: editarCliente(); break;
            case 5: excluirCliente(); break;
            case 0: printf("Encerrando o programa.\n"); break;
            default: printf("Opcao invalida.\n");
        }
    } while (opcao != 0);
    return 0;
}
