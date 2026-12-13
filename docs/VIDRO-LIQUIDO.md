# Vidro Líquido: como funciona

Este documento descreve o efeito com o `lg-shaders.h` corrigido. As partes sobre captura, ordem de pintura e tema vêm de trechos dos outros arquivos, não dos arquivos completos.

## 1. O caminho da luz

```
fundo atrás da janela
  → captura na GPU
  → desfoque Dual Kawase
  → lente nas bordas (Snell + dispersão)
  → difusão dentro do vidro + brilho do cursor
  → proteção de contraste
  → reflexo na superfície
  → conteúdo da janela, pintado por cima
```

| Arquivo | Papel |
|---|---|
| `native-effect/lg-capture.c` | Copia o que está atrás da janela |
| `native-effect/lg-blur.c` | Executa as passagens de desfoque |
| `native-effect/lg-shaders.h` | Toda a óptica (GLSL em macros C) |
| `native-effect/liquid-glass-effect.c` | Uniforms, perfis, padrões e ordem de pintura |
| `gtk-3.0/gtk.css`, `gtk-4.0/gtk.css` | Deixam os fundos transparentes |

## 2. Atrás da janela

A captura usa `cogl_framebuffer_blit` e só atualiza a área redesenhada, no máximo a cada 33 ms (janela focada) ou 66 ms (sem foco). Ela usa o `frame_rect`, para o vidro não vazar para a área de sombra. Em janela maximizada ou em tela cheia, o raio dos cantos vira zero.

O desfoque reduz e amplia a imagem várias vezes. A média é feita em luz linear aproximada (eleva ao quadrado, calcula a média, tira a raiz), o que evita bordas escurecidas entre cores fortes.

## 3. A lente

**Forma.** Uma função de distância (SDF) de retângulo arredondado diz a que distância cada pixel está da borda. Só uma faixa curva junto à borda age como lente:

`band_w = min(clamp(menor_lado × 0.075, 8, 52), menor_lado × 0.32)`

O centro é plano e deixa a luz passar reta.

**Perfil do bisel.** Com `t = 0` na borda e `t = 1` no início da face plana, a altura é `h(t) = (1 − (1 − t)⁴)^¼`. A subida é íngreme na borda e chega suave ao centro.

**Refração (Snell).** O raio que entra no vidro (índice 1,5) se curva, e o ponto do fundo que você vê se desloca:

`desvio = profundidade × tan(θ_entrada − θ_refratado)`, com `sin θ_refratado = sin θ_entrada / 1.5`

A espessura é `u_refraction` (reduzida em elementos pequenos), e a profundidade é `espessura × (1 + h)`. O desvio aponta para dentro da janela.

Desvio calculado com os padrões em perfil de janela (espessura de 34,8 px):

| Distância da borda | Janela 600×360 | Janela 1920×1080 |
|---|---|---|
| 1 px | 43,7 px | 39,5 px |
| 3 px | 30,2 px | 27,6 px |
| 6 px | 17,4 px | 18,0 px |
| 12 px | 5,4 px | 9,1 px |
| 20 px | 0,5 px | 4,0 px |

**Cantos.** A direção do desvio é calculada com um raio pelo menos igual à largura da faixa. Assim ela gira suavemente, sem vinco diagonal.

**Dispersão.** O azul tem índice maior que o vermelho e desvia mais. `u_ca` controla quanto os índices se separam em torno de 1,5.

## 4. Dentro do vidro

1. **Saturação:** reforça a cor perdida no desfoque.
2. **Difusão:** mistura a imagem com a versão de 1/4 de resolução, em luz linear, sem criar luz extra. É um pouco mais forte no canto superior esquerdo.
3. **Brilho do cursor:** uma mancha suave em torno do ponteiro, somada antes da proteção de contraste.
4. **Proteção de contraste:** compara a luminância do fundo com a do texto (`u_fg_luma`). Se faltar contraste, mistura só o necessário de um véu escuro (texto claro) ou claro (texto escuro).

A razão de contraste WCAG é `(L_claro + 0.05) / (L_escuro + 0.05)`.

A garantia tem limites. Ela vale com `u_adaptive = 1`, no interior da janela e para a cor de texto de referência. Textos cinza ou esmaecidos podem ficar abaixo de 4,5:1.

## 5. Superfície e saída

O reflexo usa o Fresnel de Schlick: quanto mais inclinada a superfície, mais ela reflete. Há um destaque de luz vinda de cima e da esquerda e um mais fraco no lado oposto. O que é refletido deixa de ser transmitido. Os 4% de reflexo da face plana são omitidos, para não criar um véu sobre toda a janela.

A saída volta para sRGB, com alpha pré-multiplicado, como o Cogl exige.

## 6. Dentro da janela

O vidro é desenhado primeiro e o conteúdo depois (`clutter_actor_continue_paint`). Por isso textos, botões e ícones não são borrados nem distorcidos.

O tema GTK deixa os fundos estruturais transparentes para o vidro aparecer. Quando há vidro sobre vidro, a janela de cima captura a de baixo já pronta, com o conteúdo dela.

## 7. Parâmetros

| No C | Padrão atual | Sugerido | Efeito |
|---|---|---|---|
| `refraction` | 24 | manter | Espessura do vidro em px (janela: ×1,45) |
| `blur_radius` | 10 | manter | Raio do desfoque |
| `chromatic_aberration` | 0.24 | 0.08 | Franjas de cor (janela: ×1,35) |
| `specular_intensity` | 0.34 | manter | Reflexos de borda (janela: ×1,30) |
| `saturation` | 1.18 | manter | Vivacidade das cores |
| `touch_glow` | 0.09 | manter | Brilho do cursor |
| `adaptive_contrast` | 0.0 (desligado) | 1.0 | Proteção de contraste |
| `fg_luminance` | 1.0 | 1.0 para texto branco | Luminância do texto |
| `min_contrast` | 4.5 | manter | Contraste mínimo |
| `diffusion` | 0.22 | manter | Espalhamento de luz |
| `corner_radius` | 15 | manter | Raio dos cantos |

Os controles da extensão do GNOME Shell podem sobrescrever esses valores em execução.

## 8. O que foi corrigido

| Antes | Agora |
|---|---|
| Vermelho desviava mais que o azul | Azul desvia mais |
| Curva de refração arbitrária | Bisel curvo com lei de Snell |
| Desvio caía a zero nos últimos 2,5 px | Transição removida |
| Vinco diagonal nos cantos | Direção contínua |
| Sem Fresnel | Fresnel de Schlick |
| Luz misturada em sRGB | Mistura em luz linear |
| Conversão aproximada escurecia tons escuros | Fórmula sRGB exata |
| Texto escuro sobre preto: 1,52:1 | 4,52:1 |
| Texto branco sob o cursor: 3,35:1 | 4,52:1 |
| Difusão adicionava luz | Só redistribui |

Os valores “antes” de contraste reproduzem a conta do arquivo original. Os valores “agora” foram medidos em renderização de teste, com a proteção no máximo.

## 9. O que ainda não é físico

- A dispersão é exagerada: o vidro comum fica perto de 0,016.
- O desfoque Kawase imita o espalhamento, não o simula.
- O fundo é tratado como encostado na face de baixo do vidro, sem segunda refração.
- Não há reflexão interna total nem absorção de cor pelo vidro.
- Saturação e brilho do cursor são escolhas visuais.

## 10. Aplicar e testar

1. Guarde o original (um commit basta).
2. Substitua `native-effect/lg-shaders.h` pelo novo. O `lg-physics-fix.glsl`, da primeira versão, não deve ser usado.
3. Se quiser os valores sugeridos, ajuste em `liquid-glass-effect.c`:

```c
self->adaptive_contrast    = 1.0f;
self->chromatic_aberration = 0.08f;
```

4. Recompile, instale como você já faz e rode `meson test` e o `test-gpu-shader`.
5. No Wayland, saia e entre na sessão para carregar a biblioteca nova.

Já verificado: compilação do cabeçalho com `gcc -Werror`, validação em GLSL 1.20 e ES 1.00 e renderização fora do GNOME. Ainda não testado: Mutter, testes do projeto e desempenho (há mais chamadas de `pow()` por pixel).

## 11. Se algo der errado

| Sintoma | O que verificar |
|---|---|
| Erro de compilação do shader | Guarde a mensagem completa, com o número da linha |
| Nada mudou na tela | Se a biblioteca foi reinstalada e a sessão reiniciada |
| Lente fraca ou forte demais | `refraction` |
| Franjas coloridas | `chromatic_aberration` |
| Janela escura ou clara demais | `adaptive_contrast` e `fg_luminance` |
| Teste de cor de pixel falha | Esperado se ele usa os valores do visual antigo |
