<div align="center">
  <img src="imagens/pixel-jeff-mario.gif" alt="QA Forge Banner" width="100%" style="max-width: 900px; border-radius: 12px;">
  <br><br>
</div>

# QA Forge

Automação de testes de API, interface, contrato e desempenho com TypeScript, Playwright, Pact e k6. Duas ferramentas nativas complementam os testes. O `qa-monitor` mede CPU e memória de um processo. O `qa-analyze` reúne essas amostras, métricas do k6 e logs JSONL em um relatório JSON.

[![CI nativo](https://github.com/j0hnWeider/QA-Forge/actions/workflows/native.yml/badge.svg?branch=main)](https://github.com/j0hnWeider/QA-Forge/actions/workflows/native.yml)
[![Suíte de qualidade](https://github.com/j0hnWeider/QA-Forge/actions/workflows/ci-quality-gate.yml/badge.svg?branch=main)](https://github.com/j0hnWeider/QA-Forge/actions/workflows/ci-quality-gate.yml)
[![Último commit](https://img.shields.io/github/last-commit/j0hnWeider/QA-Forge)](https://github.com/j0hnWeider/QA-Forge/commits/main)
[![Tamanho do repositório](https://img.shields.io/github/repo-size/j0hnWeider/QA-Forge)](https://github.com/j0hnWeider/QA-Forge)
[![Licença MIT](https://img.shields.io/github/license/j0hnWeider/QA-Forge)](LICENSE)

[Exemplo local](#exemplo-local) · [Guia das ferramentas nativas](native/README.md) · [Evidências](#evidências) · [Comandos](#comandos-principais)

## Exemplo local

Use Linux ou Windows com CMake 3.20+, compiladores C17 e C++20 e Node.js 20+. Na primeira configuração, o CMake baixa a biblioteca JSON e confere seu SHA-256. A demonstração roda sem serviços externos, instalação de pacotes npm ou credenciais.

Na raiz do repositório, compile e execute o exemplo com CTest.

```sh
cmake -S native -B dist/native -DCMAKE_BUILD_TYPE=Release
cmake --build dist/native --config Release
ctest --test-dir dist/native -C Release -R native-demo -V
```

O [exemplo](native/demo.mjs) coleta cinco amostras do próprio processo Node. A CPU e a memória variam por máquina. Os eventos HTTP e os logs são sintéticos, com resultados conhecidos para conferir o cálculo.

| Campo do relatório | Resultado esperado |
| --- | --- |
| `http_ms` | p50 de 300 ms, p95 de 480 ms e p99 de 496 ms |
| `http_failures` | 1 falha simulada em 5 requisições (20%) |
| `logs` | 4 registros de informação e 1 aviso |

Para imprimir apenas o JSON após compilar, execute `node native/demo.mjs` com Ninja ou Make. Com o gerador do Visual Studio, use `node native/demo.mjs dist/native/Release`.

## Escopo

O QA Forge é um ambiente prático para estudo e aplicação de técnicas modernas de engenharia de qualidade. O projeto aborda:

- Automação de testes de API e interface com Playwright
- Testes de performance com k6
- Testes de segurança (OWASP ZAP e cenários de injeção)
- Testes de contrato com Pact (consumer-driven)
- Pipeline CI/CD com GitHub Actions
- Relatórios interativos com Allure e Playwright Report

---

## Arquitetura e Abordagem

- Arquitetura modular com camadas independentes (API, UI, Performance, Segurança, Contrato)
- Page Object Model para testes de interface
- Cliente HTTP reutilizável para testes de API
- Testes de contrato orientados pelo consumidor com Pact
- Execução automatizada via GitHub Actions com quality gate

---

## Stack Tecnológica

| Categoria | Tecnologia |
|-----------|------------|
| Linguagens | TypeScript, JavaScript, C17 e C++20 |
| Compilação e testes nativos | CMake e CTest |
| Testes | Playwright, k6, OWASP ZAP |
| Contrato | Pact |
| Qualidade de Código | ESLint, Prettier, NYC |
| Relatórios | Allure, Playwright Report |
| CI/CD | GitHub Actions, Docker |

---

## Evidências

Capturas de execuções anteriores. Consulte os workflows no topo para o estado atual.

| Visão Geral | Testes de API |
|-------------|---------------|
| ![Todos os testes](imagens/all-tests-passing.png) | ![API](imagens/api-tests-passing.png) |

| Testes de Interface | Testes de Segurança |
|---------------------|---------------------|
| ![UI](imagens/ui-tests-passing.png) | ![Segurança](imagens/security-tests-passing.png) |

| OWASP ZAP | Pipeline CI/CD |
|-----------|----------------|
| ![OWASP ZAP](imagens/security-report-passing.png) | ![Pipeline](imagens/pipeline-passing.png) |

| Testes de Contrato | Relatório Allure |
|-------------------|------------------|
| ![Contrato](imagens/allure-contract-tests.png) | ![Allure](imagens/allure-report-passing.png) |

---

## Relatórios

Após a execução dos testes, os seguintes relatórios são gerados:

- Playwright HTML Report: `playwright-report/index.html`
- Allure Report: `npm run report:allure`
- OWASP ZAP Report: `reports/`

---

## Monitoramento e análise nativa

O [guia das ferramentas nativas](native/README.md) mostra como medir CPU e memória de um processo com C17 e analisar resultados do k6 e logs JSONL com C++20. Os testes de integração no Windows e Linux usam dados locais. O benchmark mede a vazão do analisador com amostras sintéticas.

## Comandos Principais

Os comandos da suíte dependem de serviços externos. Confira os destinos e use apenas ambientes de teste autorizados.

| Comando | Descrição |
|---------|-----------|
| `npm run test:all` | Executa toda a suíte (API + UI + Contrato) |
| `npm run test:api` | Apenas testes de API |
| `npm run test:ui` | Apenas testes de interface |
| `npm run test:contract:consumer` | Testes de contrato (consumer) |
| `npm run test:contract:provider` | Verificação do provedor |
| `npm run test:perf` | Testes de performance com k6 |
| `npm run test:security` | Testes de segurança ativos |
| `npm run test:zap` | Scanner OWASP ZAP |
| `npm run report:allure` | Gera e exibe relatório Allure |
| `npm run coverage` | Relatório de cobertura de código |

---

## Licença

MIT

---

<div align="center">

**Construindo qualidade através da prática, experimentação e aprendizado contínuo.**

</div>
