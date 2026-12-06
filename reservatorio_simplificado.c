#include <stdio.h> // Funcoes de entrada, saida e arquivos.

#define CAPACIDADE 100000.0 // Capacidade total em litros.
#define AREA 500.0 // Area efetiva de captacao em m2.
#define IDEAL 50.0 // Ocupacao ideal em porcentagem.
#define VAZAO_MAX 15.0 // Descarga adicional maxima em % por dia.
#define ABAST_MAX 10.0 // Abastecimento maximo em % por dia.
#define MARGEM 0.13 // Margem de seguranca da chuva.
#define CONVERSAO (AREA * 100 / CAPACIDADE) // Converte mm em %.

typedef enum {BAIXO, MODERADO, ALTO} Risco; // Niveis de risco.

typedef struct { // Agrupa os dados do reservatorio.
    float ocupacao, consumo, chuva; // Entradas do usuario.
    float chuvaMin, chuvaMax; // Limites da precipitacao.
    float minimo, central, maximo; // Balancos de amanha.
    float ajuste; // Intervencao recomendada.
} Reservatorio;

void calcularPrecipitacao(float chuva, float *min, float *max) { // Retorna dois valores por referencia.
    *min = chuva * (1 - MARGEM); // Cenario de menor chuva.
    *max = chuva * (1 + MARGEM); // Cenario de maior chuva.
    if (*max < 5) *max = 5; // Minimo preventivo de 5 mm no cenario superior.
}

void calcularAjuste(Reservatorio *r) { // Calcula a intervencao para amanha.
    r->minimo = r->ocupacao + r->chuvaMin * CONVERSAO - r->consumo; // Balanco minimo.
    r->central = r->ocupacao + r->chuva * CONVERSAO - r->consumo; // Balanco central.
    r->maximo = r->ocupacao + r->chuvaMax * CONVERSAO - r->consumo; // Balanco maximo.
    r->ajuste = r->central - IDEAL; // Ajuste para atingir 50%.
    if (r->maximo - r->minimo <= 100) { // Verifica se os limites de seguranca sao compativeis.
        if (r->ajuste < r->maximo - 100) r->ajuste = r->maximo - 100; // Evita excesso, se possivel.
        if (r->ajuste > r->minimo) r->ajuste = r->minimo; // Evita falta, se possivel.
    }
    if (r->ajuste > VAZAO_MAX) r->ajuste = VAZAO_MAX; // Limita a descarga.
    if (r->ajuste < -ABAST_MAX) r->ajuste = -ABAST_MAX; // Limita o abastecimento.
    r->minimo -= r->ajuste; // Aplica a intervencao ao cenario minimo.
    r->central -= r->ajuste; // Aplica a intervencao ao cenario central.
    r->maximo -= r->ajuste; // Aplica a intervencao ao cenario maximo.
}

float limitarVolume(float volume) { // Representa a ocupacao fisica.
    if (volume > 100) return 100; // A agua excedente transborda.
    if (volume < 0) return 0; // O reservatorio fica vazio.
    return volume; // Mantem valores dentro da capacidade.
}

Risco riscoTransbordamento(float volume) { // Classifica o risco de excesso.
    if (volume >= 90) return ALTO; // Proximo ou acima da capacidade.
    if (volume >= 75) return MODERADO; // Ocupacao elevada.
    return BAIXO; // Ocupacao abaixo de 75%.
}

Risco riscoEsvaziamento(float volume) { // Classifica o risco de falta.
    if (volume <= 10) return ALTO; // Proximo ou abaixo de zero.
    if (volume <= 30) return MODERADO; // Ocupacao reduzida.
    return BAIXO; // Ocupacao acima de 30%.
}

void analisarFuturo(FILE *arquivo, Reservatorio r) { // Analisa dois cenarios hipoteticos.
    float inicial = limitarVolume(r.central); // Ocupacao fisica prevista para amanha.
    float chuvoso = inicial + 3 * (r.chuva * CONVERSAO - r.consumo); // Mesma chuva por tres dias.
    float seco = inicial - 3 * r.consumo; // Tres dias sem chuva.
    float descarga = (chuvoso - 100) / 3; // Descarga diaria para evitar excesso.
    float abastecimento = (IDEAL - seco) / 3; // Abastecimento diario para buscar 50%.
    char nomes[3][10] = {"BAIXO", "MODERADO", "ALTO"}; // Textos associados ao enum.
    fprintf(arquivo, "\nANALISE DOS 3 DIAS SEGUINTES\n"); // Titulo da analise.
    fprintf(arquivo, "Caso a chuva se mantenha:\n"); // Primeiro cenario.
    fprintf(arquivo, "Ocupacao final: %.1f%%\n", limitarVolume(chuvoso)); // Ocupacao fisica final.
    fprintf(arquivo, "Risco de transbordamento: %s\n", nomes[riscoTransbordamento(chuvoso)]); // Risco final.
    if (descarga > 0) { // Se houver excesso previsto.
        fprintf(arquivo, "Descarga necessaria: %.0f L/dia\n", descarga * CAPACIDADE / 100); // Necessidade teorica.
        if (descarga > VAZAO_MAX) fprintf(arquivo, "Capacidade de descarga insuficiente.\n"); // Alerta operacional.
    }
    fprintf(arquivo, "\nCaso nao chova:\n"); // Segundo cenario.
    fprintf(arquivo, "Ocupacao final: %.1f%%\n", limitarVolume(seco)); // Ocupacao fisica final.
    fprintf(arquivo, "Risco de esvaziamento: %s\n", nomes[riscoEsvaziamento(seco)]); // Risco final.
    if (abastecimento > 0) { // Se for necessario abastecer para atingir 50%.
        fprintf(arquivo, "Abastecimento necessario para 50%%: %.0f L/dia\n", abastecimento * CAPACIDADE / 100); // Necessidade teorica.
        if (abastecimento > ABAST_MAX) fprintf(arquivo, "Capacidade de abastecimento insuficiente para a meta.\n"); // Alerta operacional.
    }
}

int gerarRelatorio(Reservatorio r) { // Escreve os resultados em arquivo.
    FILE *arquivo = fopen("relatorio.txt", "w"); // Abre o arquivo para escrita.
    if (arquivo == NULL) return 0; // Verifica erro de abertura.
    char nomes[3][10] = {"BAIXO", "MODERADO", "ALTO"}; // Textos dos riscos.
    fprintf(arquivo, "========== RELATORIO ==========\n\nPREVISAO PARA AMANHA\n"); // Cabecalho.
    fprintf(arquivo, "Ocupacao final prevista: %.1f%%\n", limitarVolume(r.central)); // Resultado central.
    if (r.ajuste > 0) fprintf(arquivo, "Descarga adicional recomendada: %.0f L\n", r.ajuste * CAPACIDADE / 100); // Descarga.
    else if (r.ajuste < 0) fprintf(arquivo, "Abastecimento recomendado: %.0f L\n", -r.ajuste * CAPACIDADE / 100); // Abastecimento.
    else fprintf(arquivo, "Nenhuma intervencao adicional necessaria.\n"); // Equilibrio.
    fprintf(arquivo, "Risco de transbordamento: %s\n", nomes[riscoTransbordamento(r.maximo)]); // Pior cenario chuvoso.
    fprintf(arquivo, "Risco de esvaziamento: %s\n", nomes[riscoEsvaziamento(r.minimo)]); // Pior cenario seco.
    if (r.central >= 49.99 && r.central <= 50.01) fprintf(arquivo, "Nivel ideal atingido: SIM\n"); // Meta atingida.
    else fprintf(arquivo, "Nivel ideal atingido: NAO\n"); // Meta nao atingida.
    if (r.maximo > 100.001) fprintf(arquivo, "ALERTA: possivel transbordamento.\n"); // Excesso residual.
    if (r.minimo < -0.001) fprintf(arquivo, "ALERTA: possivel falta de agua.\n"); // Deficit residual.
    analisarFuturo(arquivo, r); // Acrescenta os cenarios futuros.
    fprintf(arquivo, "\n===============================\n"); // Final do relatorio.
    return fclose(arquivo) == 0; // Fecha e verifica o arquivo.
}

void lerRelatorio(void) { // Le e apresenta o relatorio.
    char linha[200]; // Vetor para armazenar cada linha.
    FILE *arquivo = fopen("relatorio.txt", "r"); // Abre para leitura.
    if (arquivo == NULL) { // Verifica erro de abertura.
        printf("Erro ao abrir o relatorio.\n"); // Informa o erro.
        return; // Encerra a funcao.
    }
    while (fgets(linha, sizeof(linha), arquivo) != NULL) printf("%s", linha); // Exibe cada linha.
    fclose(arquivo); // Fecha o arquivo.
}

int main(void) { // Inicio do programa.
    Reservatorio r; // Cria a estrutura de dados.
    printf("Ocupacao atual (%%): "); // Solicita a ocupacao.
    if (scanf("%f", &r.ocupacao) != 1 || !(r.ocupacao >= 0 && r.ocupacao <= 100)) return 1; // Le e valida.
    printf("Consumo diario (%%): "); // Solicita o consumo.
    if (scanf("%f", &r.consumo) != 1 || !(r.consumo >= 0 && r.consumo <= 100)) return 1; // Le e valida.
    printf("Previsao de chuva para amanha (mm): "); // Solicita a chuva.
    if (scanf("%f", &r.chuva) != 1 || !(r.chuva >= 0 && r.chuva <= 10000)) return 1; // Le e valida.
    calcularPrecipitacao(r.chuva, &r.chuvaMin, &r.chuvaMax); // Calcula as margens.
    calcularAjuste(&r); // Calcula a intervencao e os balancos.
    if (gerarRelatorio(r)) lerRelatorio(); // Salva e exibe os resultados.
    else printf("Erro ao salvar o relatorio.\n"); // Informa falha de escrita.
    return 0; // Encerra o programa.
}
