# Biblioteca de Fatores de Ajuste Balístico

Uma biblioteca estática C++ que implementa o cálculo e aplicação de fatores de ajuste balístico conforme especificado no STANAG 4144, para projéteis não assistidos e estabilizados por rotação.

## Características Principais

- **Cálculo Preciso**: Implementa o método de Newton para funções vetoriais para determinar fatores de forma e lift
- **Interpolação Avançada**: Suporta interpolação polinomial de Lagrange e splines cúbicas
- **Interface Simples**: API bem documentada e fácil de usar
- **Documentação Completa**: Documentação gerada automaticamente com Doxygen
- **Testes Abrangentes**: Suite completa de testes unitários
- **Padrão Industrial**: Conforme STANAG 4144 da NATO

## Requisitos do Sistema

- **Compilador**: C++17 ou superior
  - GCC 7+
  - MSVC 2017+
  - Clang 6+
- **Build System**: CMake 3.16+
- **Documentação**: Doxygen (opcional)
- **Testes**: Google Test (baixado automaticamente)

## Compilação e Instalação

### 1. Clone o Repositório

```bash
git clone <url-do-repositorio>
cd AjustesBalisticos
```

### 2. Configurar e Compilar

```bash
mkdir build
cd build
cmake ..
make -j4
```

### 3. Executar Testes

```bash
ctest --verbose
```

### 4. Gerar Documentação (Opcional)

```bash
make docs
```

A documentação será gerada em `build/docs/html/index.html`.

### 5. Instalar

```bash
sudo make install
```

## Uso Básico

### Exemplo Simples

```cpp
#include "ajustes_balisticos/ajustes_balisticos.h"
#include <iostream>

using namespace AjustesBalisticos;

int main() {
    // 1. Criar dados de tiro reais
    std::vector<DadoTiro> dados = {
        {400, 8500, 25},   // elevação, alcance, deriva
        {600, 12200, 35},
        {800, 14800, 42},
        {1000, 16300, 55}
    };
    
    // 2. Configurar gerenciador
    GerenciadorAjustes gerenciador;
    int tipoProjetil = 1;
    double velocidade = 830.0;
    
    // 3. Calcular fatores de ajuste
    auto status = gerenciador.configurarDadosTiro(tipoProjetil, velocidade, dados);
    if (status != StatusCode::SUCESSO) {
        std::cerr << "Erro ao calcular fatores!" << std::endl;
        return 1;
    }
    
    // 4. Usar fatores para cálculo de trajetória
    auto resultado = gerenciador.calcularTrajetoria(600, 830, tipoProjetil);
    if (resultado.isValido()) {
        std::cout << "Alcance: " << resultado.alcance << " m" << std::endl;
        std::cout << "Deriva: " << resultado.deriva << " mils" << std::endl;
        std::cout << "Tempo: " << resultado.tempoVoo << " s" << std::endl;
    }
    
    return 0;
}
```

### Exemplo Avançado com Interpolação

```cpp
#include "ajustes_balisticos/ajustes_balisticos.h"

using namespace AjustesBalisticos;

int main() {
    GerenciadorAjustes gerenciador;
    int tipoProjetil = 1;
    
    // Configurar fatores para múltiplas velocidades
    std::vector<DadoTiro> dados800 = {{400, 7800, 22}, {600, 11200, 32}, 
                                      {800, 13500, 38}, {1000, 14800, 48}};
    std::vector<DadoTiro> dados900 = {{400, 9200, 28}, {600, 13200, 38}, 
                                      {800, 16100, 46}, {1000, 17800, 58}};
    
    gerenciador.configurarDadosTiro(tipoProjetil, 800.0, dados800);
    gerenciador.configurarDadosTiro(tipoProjetil, 900.0, dados900);
    
    // Calcular para velocidade intermediária (interpolação automática)
    auto resultado = gerenciador.calcularTrajetoria(600, 850, tipoProjetil);
    
    std::cout << "Resultado interpolado para 850 m/s:" << std::endl;
    std::cout << "Alcance: " << resultado.alcance << " m" << std::endl;
    
    return 0;
}
```

## Integração com Projetos Existentes

### Usando CMake

Adicione ao seu `CMakeLists.txt`:

```cmake
# Encontrar a biblioteca
find_library(AJUSTES_BALISTICOS_LIB AjustesBalisticos)
find_path(AJUSTES_BALISTICOS_INCLUDE ajustes_balisticos/ajustes_balisticos.h)

# Incluir headers
target_include_directories(seu_projeto PRIVATE ${AJUSTES_BALISTICOS_INCLUDE})

# Linkar biblioteca
target_link_libraries(seu_projeto ${AJUSTES_BALISTICOS_LIB})
```

### Usando Manualmente

```bash
g++ -std=c++17 -I/usr/local/include seu_arquivo.cpp -lAjustesBalisticos -o seu_programa
```

## Estrutura da API

### Classes Principais

- **`GerenciadorAjustes`**: Interface principal para todas as operações
- **`CalculadorFator`**: Cálculo dos fatores de ajuste
- **`FatorDeAjuste`**: Representação e avaliação de um fator específico

### Estruturas de Dados

- **`DadoTiro`**: Dados de um tiro real (elevação, alcance, deriva)
- **`ResultadoTrajetoria`**: Resultado de cálculo de trajetória
- **`ParametrosCalculo`**: Parâmetros de configuração dos algoritmos
- **`PolinomioCubico`**: Representação de polinômio cúbico

### Enums

- **`StatusCode`**: Códigos de retorno das operações
- **`TipoFator`**: Tipos de fatores (FORMA, LIFT, YAW_DRAG)
- **`MetodoInterpolacao`**: Métodos de interpolação disponíveis

## Configuração Avançada

### Parâmetros de Cálculo

```cpp
ParametrosCalculo parametros;
parametros.precisao = 1e-6;        // Precisão de convergência
parametros.passo = 1e-4;           // Passo para derivadas numéricas
parametros.maxIteracoes = 50;      // Máximo de iterações
parametros.twist = 18.0;           // Taxa de rotação do cano

GerenciadorAjustes gerenciador;
gerenciador.definirParametros(parametros);
```

### Callback de Progresso

```cpp
gerenciador.definirCallbackProgresso([](double progresso) {
    std::cout << "Progresso: " << (progresso * 100) << "%" << std::endl;
});
```

### Métodos de Interpolação

```cpp
// Configurar método de interpolação
gerenciador.definirMetodoInterpolacao(MetodoInterpolacao::SPLINE_CUBICA);
```

## Tratamento de Erros

A biblioteca usa códigos de erro tipados para indicar o resultado das operações:

```cpp
auto status = gerenciador.configurarDadosTiro(tipoProjetil, velocidade, dados);

switch (status) {
    case StatusCode::SUCESSO:
        std::cout << "Operação bem-sucedida" << std::endl;
        break;
    case StatusCode::ERRO_PARAMETROS_INVALIDOS:
        std::cerr << "Parâmetros inválidos" << std::endl;
        break;
    case StatusCode::ERRO_DADOS_INSUFICIENTES:
        std::cerr << "Dados insuficientes (mínimo 4 pontos)" << std::endl;
        break;
    case StatusCode::ERRO_CALCULO:
        std::cerr << "Erro durante cálculo" << std::endl;
        break;
    default:
        std::cerr << "Erro desconhecido" << std::endl;
        break;
}
```

## Validação de Dados

### Limites Válidos

- **Elevação**: 0 - 1600 mils
- **Velocidade**: 100 - 2000 m/s
- **Alcance**: > 0 m
- **Deriva**: -200 - +200 mils

### Requisitos de Dados

- **Mínimo**: 4 pontos de dados por velocidade
- **Elevações**: Devem estar em ordem crescente
- **Consistência**: Dados devem ser fisicamente consistentes

## Performance e Otimização

### Benchmarks Típicos

- **Cálculo de fatores**: ~500ms para 4 elevações
- **Interpolação**: < 1ms por operação
- **Uso de memória**: < 10MB para 100 configurações

### Dicas de Performance

1. **Reutilize o GerenciadorAjustes**: Evite criar múltiplas instâncias
2. **Cache resultados**: Para cálculos repetitivos
3. **Use interpolação**: Para velocidades intermediárias

## Limitações e Considerações

### Limitações Atuais

- Suporta apenas projéteis **não assistidos**
- Limitado a projéteis **estabilizados por rotação**
- Requer **mínimo 4 pontos** de dados reais por velocidade

### Considerações de Uso

- Dados de entrada devem ser de **alta qualidade**
- **Validação física** é realizada automaticamente
- **Interpolação** tem limites de precisão fora do intervalo de dados

## Documentação Adicional

### Documentação Completa

Execute `make docs` para gerar documentação completa com Doxygen, incluindo:
- Referência completa da API
- Exemplos detalhados
- Diagramas de classes
- Notas de implementação

### Exemplos

Veja o diretório `examples/` para:
- `exemplo_basico.cpp`: Uso básico da biblioteca
- Exemplos de integração
- Casos de uso avançados

## Contribuição

### Desenvolvimento

1. Fork o projeto
2. Crie uma branch para sua feature (`git checkout -b feature/nova-feature`)
3. Commit suas mudanças (`git commit -am 'Adiciona nova feature'`)
4. Push para a branch (`git push origin feature/nova-feature`)
5. Abra um Pull Request

### Padrões de Código

- **C++17** padrão
- **Doxygen** para documentação
- **Google Test** para testes
- **Formatação**: clang-format com estilo Google

### Testes

Todos os novos recursos devem incluir testes unitários:

```bash
# Executar testes
cd build
ctest --verbose

# Executar teste específico
./tests/RunTests --gtest_filter="CalculadorFatorTest.*"
```

## Suporte e Ajuda

### Problemas Comuns

1. **Erro de convergência**: Verifique qualidade dos dados de entrada
2. **Dados insuficientes**: Forneça pelo menos 4 pontos por velocidade
3. **Interpolação falha**: Velocidade fora do intervalo disponível

### Relatório de Bugs

Para reportar bugs, inclua:
- Versão da biblioteca
- Dados de entrada usados
- Código que reproduz o problema
- Mensagens de erro completas

## Licença

Este projeto está licenciado sob [especificar licença] - veja o arquivo LICENSE para detalhes.

## Changelog

### v1.0.0 (2024)
- Implementação inicial
- Suporte a método de Newton para cálculo de fatores
- Interpolação por polinômios de Lagrange e splines cúbicas
- API completa com documentação Doxygen
- Suite de testes unitários
- Exemplos de uso