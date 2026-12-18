# Ferramentas nativas do QA Forge

O monitor em C17 acompanha um processo local. O analisador em C++20 cruza os arquivos da mesma execução em um resumo JSON. Ambos funcionam sem o Playwright e sem acessar serviços durante a coleta.

## Compilar e testar

Na raiz do repositório, use CMake 3.20 ou superior, compiladores C17 e C++20 e Node.js 20 ou superior. A primeira configuração baixa [nlohmann/json 3.12.0](https://github.com/nlohmann/json/releases/tag/v3.12.0) e verifica o SHA-256. O build fica em `dist/native`, fora do Git.

```sh
cmake -S native -B dist/native -DCMAKE_BUILD_TYPE=Release
cmake --build dist/native --config Release
ctest --test-dir dist/native -C Release --output-on-failure
```

No Windows com Visual Studio, use `dist/native/Release` para os executáveis. Com Ninja, use `dist/native`. Em builds com LLVM-MinGW mantenha a pasta bin do compilador no PATH.

## Acompanhar um processo

Passe o PID do serviço de teste, o intervalo em milissegundos (10 a 60000) e a quantidade de amostras (1 a 1000000). Os padrões são 1000 e 10. O exemplo acompanha o próprio terminal por cinco segundos.

Linux com procfs e Bash

```sh
dist/native/qa-monitor $$ 250 20 > dist/process.jsonl
dist/native/qa-analyze dist/process.jsonl
```

Windows com PowerShell e Visual Studio

```powershell
$bin = "dist/native/Release"
& "$bin/qa-monitor.exe" $PID 250 20 | Set-Content -Encoding ascii dist/process.jsonl
& "$bin/qa-analyze.exe" dist/process.jsonl
```

CPU de 100% equivale a um núcleo ocupado. A média é ponderada pela duração dos intervalos. A memória residente é medida em bytes (working set no Windows). Os picos são os maiores valores observados entre as amostras. Processos filhos ficam fora da coleta. Se o PID encerrar antes do fim, o monitor retorna 1 e o arquivo pode estar incompleto.

## Integrar com k6 e logs

Em um cenário local autorizado, adicione `--out json=dist/k6.jsonl` ao comando `k6 run`. Para logs da aplicação, forneça JSONL com um campo textual `level`, por exemplo `{"level":"warn","message":"fila lenta"}`. Aceita UTF-8, um objeto por linha.

```sh
dist/native/qa-analyze dist/process.jsonl dist/k6.jsonl dist/app.jsonl > dist/summary.json
```

Cada arquivo é opcional. Use `-` para entrada padrão. Combine somente arquivos da mesma execução, pois a agregação por PID não distingue reinícios entre arquivos. O relatório reúne os dados sem alinhamento temporal.

| Saída | Interpretação |
| --- | --- |
| processes | Amostras, CPU média e máxima e memória residente máxima por PID |
| http_ms | p50, p95 e p99 por interpolação linear dos pontos http_req_duration |
| http_failures | Total, falhas e fração de falhas entre os pontos http_req_failed |
| logs | Quantidade por severidade, sem mensagens nem tags |
| ignored | Objetos sem métrica suportada, incluindo definições do k6 |

O analisador retorna 1 se não encontrar amostras úteis, se um arquivo falhar ou se encontrar JSON inválido ou dados inválidos em métricas reconhecidas. O código 2 indica uso incorreto da linha de comando. Verifique o código antes de consumir o relatório. Os arquivos brutos podem conter informações privadas. Mantenha-os fora do Git.

## Medir desempenho

```sh
node native/benchmark.mjs dist/native/qa-analyze 100000
```

O benchmark gera os dados antes da medição, aquece uma vez e informa a mediana de cinco execuções com inicialização do processo, entrada e saída. Compare builds na mesma máquina com a mesma quantidade de linhas. O analisador percorre os arquivos linha a linha e mantém as durações em memória para calcular percentis exatos. Para n durações, a ordenação custa O(n log n) e a memória usada pelas durações é O(n).
