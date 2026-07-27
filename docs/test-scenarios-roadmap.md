# 🧪 QA Forge — Roadmap de Cenários de Teste

> **Documento:** Plano estratégico de evolução de testes  
> **Autor:** Engenharia de Qualidade  
> **Data:** 2025  
> **Versão:** 1.0  
> **Status:** Proposto

---

## Sumário

1. [Visão Geral](#1-visão-geral)
2. [Matriz de Cobertura Atual](#2-matriz-de-cobertura-atual)
3. [Cenários por Camada](#3-cenários-por-camada)
   - 3.1 [API — Testes Funcionais](#31-api--testes-funcionais)
   - 3.2 [API — Testes de Segurança](#32-api--testes-de-segurança)
   - 3.3 [API — Testes de Contrato](#33-api--testes-de-contrato)
   - 3.4 [UI — Testes Funcionais](#34-ui--testes-funcionais)
   - 3.5 [UI — Testes de Acessibilidade e Visuais](#35-ui--testes-de-acessibilidade-e-visuais)
   - 3.6 [Performance](#36-performance)
   - 3.7 [Integração e Pipeline](#37-integração-e-pipeline)
4. [Matriz de Riscos e Prioridades](#4-matriz-de-riscos-e-prioridades)
5. [Métricas e Quality Gates](#5-métricas-e-quality-gates)
6. [Recomendações Técnicas](#6-recomendações-técnicas)

---

## 1. Visão Geral

O **QA Forge** é um framework híbrido de automação de testes que atualmente cobre **API** (ServeRest), **UI** (SauceDemo), **Performance** (k6), **Segurança** (OWASP ZAP + Playwright), e **Contrato** (Pact). Este documento propõe uma expansão estratégica e realista da suíte de testes, organizada por prioridade de negócio, risco e esforço de implementação.

### Critérios de Prioridade

| Prioridade | Critério | Esforço Estimado |
|------------|----------|------------------|
| 🔴 Crítica | Impede deploy, risco de segurança, funcionalidade principal | 2-4h por cenário |
| 🟡 Alta | Impacto significativo no usuário, regressão frequente | 4-8h por cenário |
| 🟢 Média | Melhoria de cobertura, bordas menos exploradas | 8-16h por cenário |
| ⚪ Baixa | Diferencial competitivo, polish | 16h+ por cenário |

---

## 2. Matriz de Cobertura Atual

| Categoria | Cobertura Atual | Lacunas Identificadas |
|-----------|-----------------|----------------------|
| **API: CRUD Produtos** | Criar, Atualizar, Excluir (± inválidos) | Listar com filtros, buscar por ID, concorrência |
| **API: Usuários** | ❌ Nenhum teste | CRUD completo de usuários não existe |
| **API: Carrinho/Compras** | ❌ Nenhum teste | Carrinho não é testado via API |
| **API: Login/Auth** | Login funcional + brute force | Refresh token, múltiplos dispositivos |
| **UI: Login** | Standard user apenas | Locked_out, problem, performance_glitch, error users |
| **UI: Carrinho** | Add + Remove 1 item | Múltiplos itens, continue shopping, carrinho vazio |
| **UI: Checkout** | Completo + dados inválidos | Cancelar checkout, voltar ao carrinho, CEP inválido |
| **UI: Ordenação** | ❌ Nenhum teste | Sort dropdown não é testado |
| **Performance** | Stress básico 30→60 VUs | Spike, soak, cenários por endpoint |
| **Segurança** | SQLi, XSS, Path Traversal, Headers, CORS | Rate limiting, JWT, Mass Assignment, NoSQLi |
| **Contrato** | GET/POST/PUT/DELETE produtos | Usuários, login, carrinho |
| **Acessibilidade** | ❌ Nenhum teste | Axe-core, contraste, teclado |

---

## 3. Cenários por Camada

### 3.1 API — Testes Funcionais

#### 🔴 API-101: CRUD de Usuários (GET /usuarios)
**Justificativa:** A API ServeRest expõe `/usuarios`, mas nenhum teste cobre este recurso. Usuários são a base do controle de acesso.

```gherkin
Dado que um administrador está autenticado
Quando ele lista todos os usuários
Então a resposta deve conter "usuarios" (array) e "quantidade" (number)
```

**Dados de exemplo:** `GET /usuarios` → `{ "quantidade": 5, "usuarios": [...] }`
**Critério de aceitação:** Status 200, schema com `usuarios[]` e `quantidade`. Cada usuário deve ter: `nome`, `email`, `password`, `administrador`, `_id`.

---

#### 🔴 API-102: Criar Usuário Comum (POST /usuarios)
**Justificativa:** A fixture `auth.fixture.ts` cria admins, mas nenhum teste valida a criação com o papel "comum".

```gherkin
Dado que um novo e-mail é gerado
Quando envio POST /usuarios com administrador=false
Então o status deve ser 201 e a mensagem deve conter "Cadastro realizado com sucesso"
```

**Dados de exemplo:**
```json
{
  "nome": "João Silva",
  "email": "joao_abc123@teste.com",
  "password": "123456",
  "administrador": "false"
}
```
**Critério de aceitação:** Status 201, `_id` retornado, `message` de sucesso.

---

#### 🔴 API-103: Usuário Duplicado (POST /usuarios)
**Justificativa:** Regra de negócio crítica — e-mail duplicado deve ser rejeitado (400).

```gherkin
Dado que um usuário com e-mail "teste@qa.com" já existe
Quando envio POST /usuarios com o mesmo e-mail
Então o status deve ser 400 e a mensagem deve conter "duplicado"
```

**Critério de aceitação:** Status 400 com mensagem indicando e-mail já cadastrado.

---

#### 🟡 API-104: Listar Usuário por ID (GET /usuarios/:id)
**Justificativa:** Validação de rota individual, essencial para perfis e edição.

```gherkin
Dado que um usuário com ID "abc123" existe
Quando envio GET /usuarios/abc123
Então o status deve ser 200 e o body deve conter "nome", "email", "administrador", "_id"
```

**Critério de aceitação:** Status 200, schema completo. Para ID inexistente: status 400.

---

#### 🟡 API-105: Atualizar Usuário (PUT /usuarios/:id)
**Justificativa:** Cobertura completa de CRUD de usuários.

```gherkin
Dado que um usuário com ID "abc123" existe
Quando envio PUT /usuarios/abc123 com novos dados
Então o status deve ser 200 e a mensagem deve conter "Registro alterado com sucesso"
```

**Critério de aceitação:** Status 200, campos atualizados refletidos no GET subsequente.

---

#### 🟡 API-106: Excluir Usuário (DELETE /usuarios/:id)
**Justificativa:** Cobertura completa de CRUD de usuários.

```gherkin
Dado que um usuário com ID "abc123" existe
Quando envio DELETE /usuarios/abc123
Então o status deve ser 200 e a mensagem deve conter "Registro excluído com sucesso"
```

**Critério de aceitação:** Status 200, GET subsequente retorna 400.

---

#### 🟡 API-107: Excluir Usuário com Carrinho Ativo (DELETE /usuarios/:id)
**Justificativa:** Regra de negócio — usuário com carrinho não pode ser excluído.

```gherkin
Dado que um usuário possui produtos no carrinho
Quando envio DELETE /usuarios/{id do usuário}
Então o status deve ser 400 e a mensagem deve conter "carrinho"
```

**Critério de aceitação:** Status 400 com mensagem indicando carrinho ativo.

---

#### 🔴 API-108: CRUD de Carrinho (POST /carrinhos)
**Justificativa:** Funcionalidade central do e-commerce, totalmente sem cobertura.

```gherkin
Dado que um usuário está autenticado
Quando envio POST /carrinhos com produtos válidos
Então o status deve ser 201 e a mensagem deve conter "Cadastro realizado com sucesso"
```

**Dados de exemplo:**
```json
{
  "produtos": [
    { "idProduto": "bee3c2a1-1234-5678-abcd-123456789abc", "quantidade": 2 }
  ]
}
```
**Critério de aceitação:** Status 201, carrinho criado com ID.

---

#### 🔴 API-109: Listar Carrinho (GET /carrinhos)
**Justificativa:** Visualização do carrinho é operação básica.

```gherkin
Dado que um usuário possui carrinho
Quando envio GET /carrinhos
Então o status deve ser 200 e deve conter "produtos" (array) com quantidade e idProduto
```

**Critério de aceitação:** Status 200, schema válido.

---

#### 🔴 API-110: Excluir Carrinho (DELETE /carrinhos)
**Justificativa:** Limpar carrinho, finalizar compra e cancelar compra.

```gherkin
Dado que um usuário possui carrinho com produtos
Quando envio DELETE /carrinhos
Então o status deve ser 200 e a mensagem deve conter "Registro excluído com sucesso"
```

**Critério de aceitação:** Status 200, carrinho removido, GET subsequente retorna vazio ou 400.

---

#### 🟢 API-111: Buscar Produtos por Filtros (GET /produtos?nome=&preco=)
**Justificativa:** Testes atuais de produtos não usam query params de busca.

```gherkin
Dado que existem produtos cadastrados
Quando envio GET /produtos?nome=Notebook&preco_inicio=100&preco_fim=5000
Então o status deve ser 200 e todos os produtos retornados devem conter "Notebook" no nome
```

**Critério de aceitação:** Status 200, filtro aplicado corretamente.

---

#### 🟢 API-112: Concorrência — Criar Mesmo Produto Simultaneamente
**Justificativa:** Testar race condition pode revelar falta de locks ou validações.

```gherkin
Dado que 2 requisições são enviadas simultaneamente com os mesmos dados de produto
Quando ambas são processadas
Então apenas 1 deve ser criada (status 201) e a outra deve ser rejeitada (400 ou 409)
```

**Critério de aceitação:** Um status 201, outro 400/409. Sem duplicidade no sistema.

---

#### 🟢 API-113: Idempotência de Atualização (PUT /produtos/:id)
**Justificativa:** Garantir que PUT é idempotente.

```gherkin
Dado que um produto existe com dados conhecidos
Quando envio PUT /produtos/{id} exatamente 2 vezes com os mesmos dados
Então ambas as requisições retornam 200 e o produto permanece com os mesmos dados finais
```

**Critério de aceitação:** Status 200 em ambas, dados idênticos após segunda requisição.

---

### 3.2 API — Testes de Segurança

#### 🔴 API-SEC-101: Rate Limiting por IP (429 Too Many Requests)
**Justificativa:** O teste `CT-SEC-04` já tenta detectar rate limiting mas é frágil. Precisamos de um teste determinístico.

```gherkin
Dado que 100 requisições são enviadas em 10 segundos para /produtos sem token
Quando o limite de taxa é atingido
Então o status deve ser 429 (Too Many Requests)
```

**Critério de aceitação:** Pelo menos 1 resposta 429 detectada dentro do lote.

---

#### 🔴 API-SEC-102: Token JWT Expirado (401)
**Justificativa:** Tokens expirados podem ser aceitos se a validação for falha. Teste real com JWT vencido.

```gherkin
Dado que um token JWT expirado (ex: com exp no passado) é usado
Quando envio POST /produtos com este token
Então o status deve ser 401
```

**Critério de aceitação:** Status 401, mensagem de token inválido/expirado.

---

#### 🟡 API-SEC-103: NoSQL Injection em Parâmetros
**Justificativa:** ServeRest usa MongoDB. Payloads NoSQL podem bypassar autenticação.

```gherkin
Dado que envio um payload NoSQL como email: { "$ne": null }
Quando envio POST /login
Então a API deve rejeitar (400 ou 401)
```

**Payloads:**
```json
{ "email": { "$ne": null }, "password": { "$ne": null } }
{ "email": { "$gt": "" }, "password": { "$gt": "" } }
{ "email": "admin@teste.com", "password": { "$regex": ".*" } }
```

**Critério de aceitação:** Status de rejeição (400/401), sem bypass de autenticação.

---

#### 🟡 API-SEC-104: Mass Assignment / Parameter Pollution
**Justificativa:** Tentar passar `administrador: "true"` na criação de produto ou `isAdmin` no body.

```gherkin
Dado que um usuário comum está autenticado
Quando envio POST /produtos com campo extra "administrador: true"
Então o campo extra deve ser ignorado e status 201 retornado (ou 400)
```

**Critério de aceitação:** Campo extra não altera comportamento.

---

#### 🟢 API-SEC-105: Cabeçalho X-XSS-Protection
**Justificativa:** Header de segurança adicional.

```gherkin
Dado que faço GET /produtos
Quando verifico os cabeçalhos de resposta
Então X-XSS-Protection deve estar presente (ou documentado como ausente)
```

**Critério de aceitação:** Header presente ou documentação justificando ausência.

---

#### 🟢 API-SEC-106: Cabeçalho X-Permitted-Cross-Domain-Policies
**Justificativa:** Prevenir uso indevido de arquivos de política cross-domain.

```gherkin
Dado que faço GET /produtos
Quando verifico os cabeçalhos
Então X-Permitted-Cross-Domain-Policies deve ser "none"
```

**Critério de aceitação:** Header presente ou documentação.

---

### 3.3 API — Testes de Contrato

#### 🔴 CT-API-CONTRACT-101: POST /usuarios (Consumer)
**Justificativa:** CRUD de usuários não tem contrato definido.

```gherkin
Dado que o consumidor espera criar um usuário com nome, email, password, administrador
Quando envia POST /usuarios
Então o mock deve retornar 201 com message e _id
```

**Critério de aceitação:** Pact gerado e verificado.

---

#### 🔴 CT-API-CONTRACT-102: GET /usuarios (Consumer)
**Justificativa:** Listagem de usuários sem contrato.

```gherkin
Dado que o consumidor espera listar usuários
Quando envia GET /usuarios
Então o mock deve retornar 200 com quantidade e usuarios array
```

**Critério de aceitação:** Pact gerado e verificado.

---

#### 🟡 CT-API-CONTRACT-103: DELETE /usuarios/:id (Consumer)
**Justificativa:** Exclusão de usuário sem contrato.

```gherkin
Dado que o consumidor espera excluir um usuário
Quando envia DELETE /usuarios/{id}
Então o mock deve retornar 200 com mensagem de sucesso
```

**Critério de aceitação:** Pact gerado e verificado.

---

#### 🟡 CT-API-CONTRACT-104: POST /carrinhos (Consumer)
**Justificativa:** Carrinho é funcionalidade sem contrato.

```gherkin
Dado que o consumidor espera criar um carrinho com array de produtos
Quando envia POST /carrinhos
Então o mock deve retornar 201 com message e _id
```

**Critério de aceitação:** Pact gerado e verificado.

---

#### 🟢 CT-API-CONTRACT-105: POST /produtos — Produto Duplicado (Consumer)
**Justificativa:** Cenário de erro não coberto no contrato.

```gherkin
Dado que um produto com mesmo nome já existe
Quando envia POST /produtos com nome duplicado
Então o mock deve retornar 400 com mensagem de duplicidade
```

**Critério de aceitação:** Pact gerado com cenário de 400.

---

### 3.4 UI — Testes Funcionais

#### 🔴 UI-101: Login — Usuário Bloqueado (locked_out_user)
**Justificativa:** SauceDemo tem usuários específicos para testar blockers. Ignorá-los é perder cobertura crítica.

```gherkin
Dado que o usuário "locked_out_user" está na página de login
Quando ele tenta fazer login com "secret_sauce"
Então a mensagem de erro deve conter "locked out"
```

**Critério de aceitação:** Mensagem de erro exibida, login não ocorre.

---

#### 🔴 UI-102: Login — Usuário Problemático (problem_user)
**Justificativa:** Este usuário simula comportamentos inconsistentes (imagens quebradas, etc).

```gherkin
Dado que o usuário "problem_user" faz login
Quando a página de inventário carrega
Então as imagens dos produtos devem ser válidas (src não quebrado)
```

**Critério de aceitação:** `naturalWidth` > 0 para todas as imagens ou falha documentada.

---

#### 🟡 UI-103: Login — Usuário Performance Glitch (performance_glitch_user)
**Justificativa:** Testar se a aplicação lida com lentidão simulada.

```gherkin
Dado que o usuário "performance_glitch_user" tenta fazer login
Quando a página de inventário carrega
Então o tempo de carregamento deve ser < 10 segundos (timeout ampliado)
```

**Critério de aceitação:** Login concluído (pode ser lento, mas não falha).

---

#### 🟡 UI-104: Login — Usuário Error (error_user)
**Justificativa:** Usuário que simula erros aleatórios na UI.

```gherkin
Dado que o usuário "error_user" faz login
Quando ele adiciona um produto ao carrinho
Então o contador do carrinho deve incrementar corretamente
```

**Critério de aceitação:** Operações básicas funcionam apesar de erros simulados.

---

#### 🔴 UI-105: Ordenar Produtos — Menor Preço (Price low to high)
**Justificativa:** Sort dropdown não é testado. Funcionalidade de e-commerce essencial.

```gherkin
Dado que o usuário está na página de inventário
Quando ele seleciona "Price (low to high)" no dropdown de ordenação
Então os produtos devem estar ordenados por preço crescente
```

**Critério de aceitação:** Preços em ordem ascendente.

---

#### 🔴 UI-106: Ordenar Produtos — Maior Preço (Price high to low)
**Justificativa:** Complemento do teste anterior.

```gherkin
Dado que o usuário está na página de inventário
Quando ele seleciona "Price (high to low)" no dropdown
Então os produtos devem estar ordenados por preço decrescente
```

**Critério de aceitação:** Preços em ordem descendente.

---

#### 🔴 UI-107: Ordenar Produtos — Nome A-Z
**Justificativa:** Ordenação alfabética.

```gherkin
Dado que o usuário está na página de inventário
Quando ele seleciona "Name (A to Z)" no dropdown
Então os nomes dos produtos devem estar em ordem alfabética
```

**Critério de aceitação:** Nomes ordenados A-Z.

---

#### 🔴 UI-108: Ordenar Produtos — Nome Z-A
**Justificativa:** Ordenação reversa.

```gherkin
Dado que o usuário está na página de inventário
Quando ele seleciona "Name (Z to A)" no dropdown
Então os nomes dos produtos devem estar em ordem alfabética reversa
```

**Critério de aceitação:** Nomes ordenados Z-A.

---

#### 🟡 UI-109: Carrinho — Múltiplos Produtos (Adicionar 3 Itens)
**Justificativa:** Teste atual só adiciona 1 item. E-commerce real tem múltiplos itens.

```gherkin
Dado que o usuário está na página de inventário
Quando ele adiciona 3 produtos diferentes ao carrinho
Então o badge do carrinho deve mostrar "3"
```

**Critério de aceitação:** Badge count = 3.

---

#### 🟡 UI-110: Carrinho — Continue Shopping
**Justificativa:** Botão "Continue Shopping" não é testado.

```gherkin
Dado que o usuário está na página do carrinho com produtos
Quando ele clica em "Continue Shopping"
Então ele deve retornar à página de inventário
```

**Critério de aceitação:** URL contém `inventory.html`.

---

#### 🟡 UI-111: Checkout — Cancelar na Primeira Etapa
**Justificativa:** Fluxo de cancelamento não testado.

```gherkin
Dado que o usuário está na página de checkout (step one)
Quando ele clica em "Cancel"
Então ele deve retornar ao carrinho com os produtos preservados
```

**Critério de aceitação:** URL contém `cart.html`, itens do carrinho intactos.

---

#### 🟡 UI-112: Checkout — Cancelar na Segunda Etapa (Overview)
**Justificativa:** Cancelamento em etapa mais avançada do fluxo.

```gherkin
Dado que o usuário está na página de overview do checkout
Quando ele clica em "Cancel"
Então ele deve retornar à página de inventário
```

**Critério de aceitação:** URL contém `inventory.html`.

---

#### 🟢 UI-113: Carrinho — Carrinho Vazio
**Justificativa:** Estado de borda não testado.

```gherkin
Dado que o usuário está na página do carrinho sem produtos
Quando a página carrega
Então deve exibir "Your cart is empty" ou indicar que não há itens
```

**Critério de aceitação:** Mensagem ou indicador visual de carrinho vazio.

---

#### 🟢 UI-114: Carrinho — Remover Um de Múltiplos Itens
**Justificativa:** Remoção seletiva.

```gherkin
Dado que o usuário tem 3 produtos no carrinho
Quando ele remove apenas o segundo produto
Então o carrinho deve conter 2 produtos e o badge deve mostrar "2"
```

**Critério de aceitação:** Badge count = 2, itens restantes correspondem aos produtos não removidos.

---

#### 🟢 UI-115: Login — Senha Inválida
**Justificativa:** Cenário de erro básico não testado na UI.

```gherkin
Dado que o usuário "standard_user" está na página de login
Quando ele insere senha "wrong_password"
Então a mensagem de erro deve conter "Username and password do not match"
```

**Critério de aceitação:** Mensagem de erro exibida, URL permanece na página de login.

---

#### 🟢 UI-116: Login — Usuário Inválido
**Justificativa:** Complemento do teste anterior.

```gherkin
Dado que um usuário inexistente "fake_user_123" tenta fazer login
Quando ele insere qualquer senha
Então a mensagem de erro deve conter "Username and password do not match"
```

**Critério de aceitação:** Mensagem de erro exibida, sem vazamento de informação se usuário existe ou não.

---

#### 🟢 UI-117: Visualização de Detalhes do Produto
**Justificativa:** Clicar em um produto para ver detalhes não é testado.

```gherkin
Dado que o usuário está na página de inventário
Quando ele clica no nome do primeiro produto
Então a página de detalhes do produto deve carregar com nome, preço, descrição e imagem
```

**Critério de aceitação:** URL contém `inventory-item.html?id=`, todos os campos visíveis.

---

#### 🟢 UI-118: Carrinho — Persistência após Navegação
**Justificativa:** Verificar se o carrinho mantém estado entre páginas.

```gherkin
Dado que o usuário adiciona 2 produtos ao carrinho
Quando ele navega para o carrinho, volta ao inventário e vai para o checkout
Então o badge deve sempre mostrar "2" e o carrinho deve ter 2 itens
```

**Critério de aceitação:** Badge consistente em todas as páginas.

---

#### 🟢 UI-119: Logout e Login com Outro Usuário
**Justificativa:** Troca de conta não testada.

```gherkin
Dado que "standard_user" está logado
Quando ele faz logout e faz login como "problem_user"
Então a página de inventário deve carregar com os dados do novo usuário
```

**Critério de aceitação:** Login bem-sucedido como novo usuário, dados refletem o perfil.

---

### 3.5 UI — Testes de Acessibilidade e Visuais

#### 🟡 UI-A11Y-101: Análise de Acessibilidade com Axe-core
**Justificativa:** Acessibilidade é requisito legal (WCAG) em muitos contextos. Sem nenhum teste atual.

```gherkin
Dado que a página de login/inventário/carrinho/checkout está carregada
Quando executo o Axe-core via @axe-core/playwright
Então não devem ser encontradas violações de nível crítico ou sério
```

**Critério de aceitação:** 0 violações de nível "critical" ou "serious".

---

#### 🟡 UI-A11Y-102: Navegação por Teclado — Login
**Justificativa:** Usuários de teclado devem conseguir fazer login.

```gherkin
Dado que a página de login está carregada
Quando o usuário navega via Tab e pressiona Enter no botão de login
Então o login deve ser executado (ou erro exibido para credenciais inválidas)
```

**Critério de aceitação:** Fluxo completo de login via teclado.

---

#### 🟡 UI-A11Y-103: Contraste de Cores
**Justificativa:** Baixo contraste afeta usuários com deficiência visual.

```gherkin
Dado que a página de inventário está carregada
Quando verifico o contraste de texto vs fundo
Então a taxa de contraste deve ser >= 4.5:1 para texto normal
```

**Critério de aceitação:** Axe-core ou WCAG Contrast Checker passa.

---

#### 🟢 UI-VISUAL-101: Screenshot Comparison — Página de Login
**Justificativa:** Testes visuais detectam regressões de CSS que testes funcionais não pegam.

```gherkin
Dado que a página de login está carregada
Quando tiro um screenshot e comparo com a baseline
Então a diferença deve ser < 1% dos pixels
```

**Ferramenta sugerida:** `playwright` com `expect(page).toHaveScreenshot()`
**Critério de aceitação:** Diferença ≤ 1%.

---

#### 🟢 UI-VISUAL-102: Screenshot Comparison — Inventário com Produtos
**Justificativa:** Layout de grid de produtos é propenso a regressão.

```gherkin
Dado que o usuário está logado na página de inventário
Quando tiro um screenshot da grade de produtos
Então a diferença com a baseline deve ser < 1%
```

**Critério de aceitação:** Diferença ≤ 1%.

---

### 3.6 Performance

#### 🔴 PERF-101: Teste de Pico (Spike Test) — API /produtos
**Justificativa:** O teste atual (`stress-test.js`) só testa a homepage do SauceDemo. Precisamos testar a API sob carga.

**Cenário:** 0 → 100 VUs em 30s, mantém por 1min, volta a 0 em 30s.

```
http_req_duration: p(95) < 3000ms
http_req_failed: < 1%
```

**Endpoint:** `https://serverest.dev/produtos`

---

#### 🔴 PERF-102: Teste de Carga Constante (Soak Test) — API /produtos
**Justificativa:** Vazamento de memória ou degradação ao longo do tempo.

**Cenário:** 50 VUs constantes por 10 minutos.

```
http_req_duration: p(95) < 2000ms
http_req_failed: < 1%
```

---

#### 🟡 PERF-103: Teste de Burst — Múltiplos Endpoints
**Justificativa:** Simular usuário real: login → listar → criar → buscar.

**Cenário:** 30 VUs executando o fluxo: POST /login → GET /produtos → POST /produtos → GET /produtos/{id}

```
http_req_duration: p(95) < 4000ms (fluxo completo)
```

---

#### 🟡 PERF-104: Teste de Stress — UI SauceDemo (Fluxo de Compra)
**Justificativa:** O teste atual só faz GET na homepage. Precisamos testar o fluxo de compra.

**Cenário:** Usando k6 browser ou script simulando: login → add to cart → checkout.

```
browser_http_req_duration: p(95) < 5000ms
```

---

#### 🟢 PERF-105: Teste de Endurance — API /carrinhos
**Justificativa:** Carrinho pode ter estado compartilhado ou problemas de concorrência.

**Cenário:** 20 VUs executando POST/GET/DELETE /carrinhos por 15 minutos.

```
http_req_duration: p(95) < 2000ms
http_req_failed: < 0.1%
```

---

#### 🟢 PERF-106: Análise de Pontos Fracos (Breakpoint Test)
**Justificativa:** Encontrar o limite real da API.

**Cenário:** Incrementar VUs gradualmente (10, 20, 50, 100, 200...) até a API começar a falhar.

**Critério de aceitação:** Documentar o ponto de ruptura.

---

### 3.7 Integração e Pipeline

#### 🟡 CI-101: Matrix de Browsers (Chromium + Firefox + WebKit)
**Justificativa:** UI tests só rodam em Chromium. Cross-browser é essencial.

**Implementação:** Adicionar ao `playwright.config.ts` os projetos `firefox` e `webkit` para testes de UI.

**Critério de aceitação:** Pipeline roda UI tests em 3 engines e reporta resultados separados.

---

#### 🟢 CI-102: Quality Gate com Métricas
**Justificativa:** Pipeline atual não tem gate baseado em métricas.

**Métricas sugeridas:**
- 0% de falhas em testes críticos
- Cobertura de código ≥ 60%
- Nenhuma vulnerabilidade crítica no ZAP
- p(95) < 2000ms nos testes de performance

**Critério de aceitação:** Pipeline falha se gates não forem atingidos.

---

#### 🟢 CI-103: Notificações no Slack/Teams via Webhook
**Justificativa:** Time precisa ser notificado de falhas sem precisar abrir o GitHub Actions.

**Implementação:** GitHub Actions notify action ou script pós-pipeline.

**Critério de aceitação:** Notificação enviada contendo: status (✅/❌), quantidade de testes passou/falhou, link para relatório.

---

#### 🟢 CI-104: Relatório de Cobertura Publicado como Artefato
**Justificativa:** `nyc` está configurado mas relatório não é publicado.

**Critério de aceitação:** Em todo `push` na main, relatório de cobertura é gerado e disponível como artefato do workflow.

---

## 4. Matriz de Riscos e Prioridades

| Risco | Cenários | Prioridade | Impacto |
|-------|----------|------------|---------|
| Quebra de CRUD de Usuários | API-101 a API-107 | 🔴 Crítica | Impede cadastro de novos usuários |
| Quebra de Carrinho | API-108 a API-110 | 🔴 Crítica | Impede compras |
| Vazamento de Dados (NoSQLi) | API-SEC-103 | 🔴 Crítica | Risco de segurança |
| Usuário Bloqueado Consegue Login | UI-101 | 🔴 Crítica | Bug de autenticação |
| Ordenação Quebrada | UI-105 a UI-108 | 🔴 Crítica | Experiência do usuário |
| Acessibilidade Zero | UI-A11Y-101 | 🟡 Alta | Risco legal/regulatório |
| Performance Degradada | PERF-101 a PERF-104 | 🟡 Alta | Experiência do usuário |
| Cross-browser Quebrado | CI-101 | 🟡 Alta | Perda de usuários |
| Contrato de Usuários Inconsistente | CT-API-CONTRACT-101 a 103 | 🟡 Alta | Integração com outros sistemas |
| Visual Quebrado | UI-VISUAL-101, 102 | 🟢 Média | Aparência |
| Cobertura de Código Baixa | CI-102, 104 | 🟢 Média | Manutenibilidade |
| Notificações de Falha | CI-103 | 🟢 Média | Resposta a incidentes |

---

## 5. Métricas e Quality Gates

### Métricas Alvo (pós-implementação)

| Métrica | Atual | Alvo | Como Medir |
|---------|-------|------|------------|
| Cobertura de código | ~30% | ≥ 60% | nyc |
| Testes de API (funcionais) | 8 | 30+ | Playwright |
| Testes de UI | 5 | 25+ | Playwright |
| Testes de segurança | 8 | 15+ | Playwright + ZAP |
| Testes de performance | 1 script | 5+ scripts | k6 |
| Testes de contrato | 5 consumer + 3 provider | 10 consumer + 5 provider | Pact |
| Testes de acessibilidade | 0 | 5+ | Axe-core |
| Testes visuais | 0 | 3+ | Playwright screenshot |
| VUs em stress test | 60 | 200+ | k6 |
| Browsers testados | 1 | 3 (Chromium, Firefox, WebKit) | Playwright |

### Quality Gates Propostos (Pipeline)

1. **Gate 1 — Lint:** ESLint + Prettier passam sem erros
2. **Gate 2 — Testes Críticos:** 100% de sucesso em testes com tag `smoke`
3. **Gate 3 — Segurança:** ZAP scan sem vulnerabilidades "High"
4. **Gate 4 — Performance:** p(95) < 2000ms no k6 stress test
5. **Gate 5 — Contrato:** Verificação de provider passa
6. **Gate 6 — Cobertura:** ≥ 50% (inicial), evoluindo para ≥ 60%

---

## 6. Recomendações Técnicas

### 6.1 Dependências a Adicionar

```json
{
  "devDependencies": {
    "@axe-core/playwright": "^4.9.0",
    "pixelmatch": "^5.3.0",
    "pngjs": "^7.0.0",
    "@playwright/test": "^1.42.0"
  }
}
```

### 6.2 Sugestão de Estrutura de Diretórios

```
src/
  api/
    tests/
      products-crud.spec.ts        # ✅ existente
      products.spec.ts             # ✅ existente
      users-crud.spec.ts           # ➕ novo
      cart-crud.spec.ts            # ➕ novo
      products-search.spec.ts      # ➕ novo
      products-concurrency.spec.ts # ➕ novo
  ui/
    tests/
      checkout-flow.spec.ts        # ✅ existente
      login-flow.spec.ts           # ➕ novo (expandido)
      cart-flow.spec.ts            # ➕ novo (expandido)
      sorting.spec.ts              # ➕ novo
      a11y.spec.ts                 # ➕ novo
      visual.spec.ts               # ➕ novo
  performance/
    stress-test.js                 # ✅ existente
    spike-test.js                  # ➕ novo
    soak-test.js                   # ➕ novo
    burst-test.js                  # ➕ novo
  security/
    advanced-injection.spec.ts     # ➕ novo
    rate-limiting.spec.ts          # ➕ novo
  contract/
    consumer/
      products-consumer.spec.ts    # ✅ existente
      users-consumer.spec.ts       # ➕ novo
      cart-consumer.spec.ts        # ➕ novo
    provider/
      products-provider.spec.ts    # ✅ existente
      users-provider.spec.ts       # ➕ novo
      cart-provider.spec.ts        # ➕ novo
```

### 6.3 Ordem de Implementação Sugerida

| Sprint | Foco | Cenários | Esforço |
|--------|------|----------|---------|
| **Sprint 1** | 🔴 Críticos API | API-101 a API-110, API-SEC-101, 102 | 3 dias |
| **Sprint 2** | 🔴 Críticos UI | UI-101 a UI-108, UI-109 a UI-112 | 3 dias |
| **Sprint 3** | 🟡 Contratos | CT-API-CONTRACT-101 a 104 | 2 dias |
| **Sprint 4** | 🟡 Performance | PERF-101 a PERF-104 | 3 dias |
| **Sprint 5** | 🟢 Acessibilidade + Visual | UI-A11Y-101 a 103, UI-VISUAL-101, 102 | 3 dias |
| **Sprint 6** | 🟢 Pipeline + Métricas | CI-101 a CI-104, ajustes finos | 3 dias |

**Total estimado:** ~17 dias de desenvolvimento para implementação completa.

---

## Apêndice: Resumo Rápido de Prioridades

| ID | Nome | Prioridade | Esforço |
|----|------|------------|---------|
| API-101 | CRUD Usuários (GET) | 🔴 | 2h |
| API-102 | Criar Usuário Comum | 🔴 | 1h |
| API-103 | Usuário Duplicado | 🔴 | 1h |
| API-108 | CRUD Carrinho (POST) | 🔴 | 2h |
| API-109 | Listar Carrinho | 🔴 | 1h |
| API-110 | Excluir Carrinho | 🔴 | 1h |
| API-SEC-101 | Rate Limiting | 🔴 | 2h |
| API-SEC-102 | JWT Expirado | 🔴 | 1h |
| CT-API-CONTRACT-101 | POST /usuarios | 🔴 | 2h |
| CT-API-CONTRACT-102 | GET /usuarios | 🔴 | 1h |
| UI-101 | Login locked_out_user | 🔴 | 1h |
| UI-105 | Ordenar Menor Preço | 🔴 | 1h |
| UI-106 | Ordenar Maior Preço | 🔴 | 1h |
| UI-107 | Ordenar Nome A-Z | 🔴 | 1h |
| UI-108 | Ordenar Nome Z-A | 🔴 | 1h |
| PERF-101 | Spike Test API | 🔴 | 3h |
| PERF-102 | Soak Test API | 🔴 | 3h |
| API-104 | Listar Usuário por ID | 🟡 | 1h |
| API-105 | Atualizar Usuário | 🟡 | 1h |
| API-106 | Excluir Usuário | 🟡 | 1h |
| API-107 | Excluir Usuário c/ Carrinho | 🟡 | 2h |
| API-SEC-103 | NoSQL Injection | 🟡 | 2h |
| API-SEC-104 | Mass Assignment | 🟡 | 1h |
| CT-API-CONTRACT-103 | DELETE /usuarios/:id | 🟡 | 1h |
| CT-API-CONTRACT-104 | POST /carrinhos | 🟡 | 2h |
| UI-102 | Login problem_user | 🟡 | 1h |
| UI-103 | Login performance_glitch_user | 🟡 | 1h |
| UI-104 | Login error_user | 🟡 | 1h |
| UI-109 | Carrinho Múltiplos Itens | 🟡<execute_command>
<command>
cd c:/Users/john.weider/Desktop/QA_Forge; mkdir docs
</command>
</execute_command>
