# Maré Morta 1.6

**Autoria:** [@calielfpinheiro12-sketch](https://github.com/calielfpinheiro12-sketch)

Jogo solo e offline em primeira pessoa. Uma horda de zumbis invadiu a Beira-Mar de Fortaleza. Saia da Feirinha, ligue as seis antenas de emergência e chegue à jangada no Mucuripe.

## Downloads e instalação

### Android

[Baixar Maré Morta 1.6 para Android (.apk)](../../dist/Mare-Morta-1.6-Android-calielfpinheiro12-sketch.apk)

1. Abra o APK pela pasta **Downloads** e toque em **Instalar**.
2. Se o Android solicitar, autorize a instalação pelo aplicativo que abriu o arquivo.
3. Abra **Maré Morta** e jogue com o celular na horizontal.

Se a edição de teste anterior ainda estiver instalada, desinstale-a antes. O APK com o ícone usa outra chave de assinatura. A instalação em aparelho Android físico ainda precisa ser confirmada.

### Fedora Linux x86_64

[Baixar Maré Morta 1.6 para Fedora (.tar.gz)](../../dist/Mare-Morta-1.6-Fedora-calielfpinheiro12-sketch.tar.gz)

No terminal, a partir da pasta do download, extraia e abra o jogo:

```bash
tar -xzf Mare-Morta-1.6-Fedora-calielfpinheiro12-sketch.tar.gz
cd Mare-Morta-1.6
./mare-morta
```

Para adicionar o jogo com o ícone ao menu de aplicativos, execute `./instalar-icone.sh` na pasta extraída. O atalho é instalado para o seu usuário, sem `sudo`.

Se faltar a biblioteca SDL2, execute `sudo dnf install 'libSDL2-2.0.so.0()(64bit)'`. Se as teclas de movimento falharem no Wayland, abra com `./mare-morta --x11` em uma sessão com XWayland disponível. No Fedora, **F3** exibe o diagnóstico de movimento.

## Controles

| Ação | Fedora | Android |
|---|---|---|
| Andar | W, A, S, D | Disco à esquerda |
| Mirar | Mouse | Arraste o cenário |
| Correr ou pular | Shift ou Espaço | **Correr** ou **Pular** |
| Disparar | Clique esquerdo ou Ctrl esquerdo | **Pulso** |
| Golpear com o remo | F ou clique direito | **Remo** |
| Interagir ou descer do veículo | E | **Usar** ou **Descer** |
| Aplicar soro | Q | **Soro** |
| Pausar ou retomar | Esc para pausar, Enter para retomar | **Pausa** ou **Continuar** |

## Como sobreviver

- Siga o indicador no alto da tela até a antena mais próxima. Saia do veículo para ativá-la. Com as seis ligadas, interaja com a jangada.
- Passe sobre as caixas amarelas para recolher oito cargas de pulso e sobre as verdes para ganhar uma dose de soro.
- Após uma mordida, você tem **20 segundos** para aplicar o soro **a pé**. A dose cura a infecção e recupera até 35 pontos de vida.
- A bicicleta facilita a fuga. O buggy derruba zumbis enquanto está em movimento.

| Zumbi | Como reconhecer | Resistência |
|---|---|---|
| Errante | Camisa verde, velocidade média | Dois pulsos |
| Corredor | Faixa laranja, rápido | Um pulso |
| Pescador | Chapéu de palha, lento e com mordida mais forte | Quatro pulsos |

Os rosnados indicam que há zumbis por perto. As mordidas têm um som próprio. Durante a partida, o **Forró Pirata** atrai a horda, a **Maré Lunar** aumenta o pulo, a **Entrega Maluca** espalha suprimentos e o **Arrastão de Patins** traz reforços mais rápidos.

A trilha original *Vento do Mucuripe* é um baião em estilo 8-bit. A música pausa junto com a partida. Fechar o jogo encerra a sessão.

## Código-fonte

Compile o Fedora com `make -B` em `fedora/Mare-Morta-1.6`. Para gerar um APK em `android`, rode `python3 build.py` com o pacote Python `cryptography` instalado. O script gera uma nova chave de teste a cada compilação.
