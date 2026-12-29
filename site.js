// Sem este arquivo o site continua funcionando: ele só acrescenta filtro, vídeo na página e o desafio binário.

// Miniatura que não carregar some e deixa o fundo com o ícone de vídeo.
document.querySelectorAll('.capa img, .video img').forEach((img) => {
  const some = () => { img.style.visibility = 'hidden'; };
  if (img.complete && !img.naturalWidth && img.loading !== 'lazy') some();
  img.addEventListener('error', some);
});

// Vídeo: troca a capa pelo player só depois do clique.
document.querySelectorAll('.video a').forEach((link) => {
  link.addEventListener('click', (ev) => {
    if (ev.ctrlKey || ev.metaKey || ev.shiftKey) return;
    ev.preventDefault();
    const caixa = link.parentElement;
    const quadro = document.createElement('iframe');
    quadro.src = `https://www.youtube-nocookie.com/embed/${caixa.dataset.video}?autoplay=1`;
    quadro.title = link.textContent.trim();
    quadro.allow = 'autoplay; encrypted-media; picture-in-picture; fullscreen';
    quadro.referrerPolicy = 'strict-origin-when-cross-origin';
    quadro.allowFullscreen = true;
    caixa.replaceChildren(quadro);
    quadro.focus();
  });
});

// Filtro de projetos. O tema também vale no endereço, como /projetos#escola
const filtros = document.querySelector('.filtros');
if (filtros) {
  const botoes = [...filtros.querySelectorAll('button')];
  const cartoes = [...document.querySelectorAll('#projetos .cartao')];
  const aplicar = (tema) => {
    if (!botoes.some((b) => b.dataset.filtro === tema)) tema = '';
    botoes.forEach((b) => b.setAttribute('aria-pressed', b.dataset.filtro === tema));
    cartoes.forEach((c) => { c.hidden = Boolean(tema) && c.dataset.tema !== tema; });
    document.getElementById('contagem').textContent =
      `${cartoes.filter((c) => !c.hidden).length} projetos na lista`;
  };
  filtros.hidden = false;
  filtros.addEventListener('click', (ev) => {
    const b = ev.target.closest('button');
    if (!b) return;
    aplicar(b.dataset.filtro);
    history.replaceState(null, '', b.dataset.filtro ? `#${b.dataset.filtro}` : location.pathname);
  });
  addEventListener('hashchange', () => aplicar(location.hash.slice(1)));
  aplicar(location.hash.slice(1));
}

// Desafio binário
const binario = document.querySelector('.binario');
if (binario) {
  const bits = [...binario.querySelectorAll('.bits button')];
  const alvo = document.getElementById('alvo');
  const soma = document.getElementById('soma');
  const conferir = () => {
    const ligados = bits.filter((b) => b.getAttribute('aria-pressed') === 'true');
    const total = ligados.reduce((t, b) => t + Number(b.dataset.valor), 0);
    const conta = ligados.length > 1 ? `${ligados.map((b) => b.dataset.valor).join(' + ')} = ${total}` : String(total);
    const codigo = bits.map((b) => (ligados.includes(b) ? 1 : 0)).join('');
    soma.textContent = total === Number(alvo.textContent)
      ? `Acertou! ${conta}. Em binário: ${codigo}`
      : `Sua soma: ${conta}`;
  };
  const marcar = (b, ligado) => {
    b.setAttribute('aria-pressed', ligado);
    b.querySelector('span').textContent = ligado ? '1' : '0';
  };
  bits.forEach((b) => b.addEventListener('click', () => {
    marcar(b, b.getAttribute('aria-pressed') !== 'true');
    conferir();
  }));
  document.getElementById('novo').addEventListener('click', () => {
    const antes = Number(alvo.textContent);
    let n = antes;
    while (n === antes) n = 1 + Math.floor(Math.random() * 31);
    alvo.textContent = n;
    bits.forEach((b) => marcar(b, false));
    conferir();
  });
  binario.hidden = false;
}

// Desafio das casas do xadrez
const xadrez = document.querySelector('.xadrez');
if (xadrez) {
  const casas = [...xadrez.querySelectorAll('[data-casa]')];
  const pedida = document.getElementById('casa');
  const resposta = document.getElementById('resposta');
  const apagar = () => casas.forEach((c) => c.setAttribute('aria-pressed', false));
  casas.forEach((c) => c.addEventListener('click', () => {
    apagar();
    c.setAttribute('aria-pressed', true);
    const nome = c.dataset.casa;
    if (nome !== pedida.textContent) {
      resposta.textContent = `Você acendeu ${nome}. Tente de novo.`;
      return;
    }
    const coluna = 'abcdefgh'.indexOf(nome[0]) + 1;
    const total = coluna + Number(nome[1]);
    const par = total % 2 === 0;
    resposta.textContent = `Acertou! A letra ${nome[0]} é a coluna ${coluna}, e ${coluna} + ${nome[1]} = ${total}. `
      + `Soma ${par ? 'par, casa escura' : 'ímpar, casa clara'}. Será que isso vale para todas?`;
  }));
  document.getElementById('outra').addEventListener('click', () => {
    const antes = pedida.textContent;
    while (pedida.textContent === antes) {
      pedida.textContent = casas[Math.floor(Math.random() * 64)].dataset.casa;
    }
    apagar();
    resposta.textContent = 'Toque em uma casa.';
  });
  xadrez.hidden = false;
}

// Desafio do Super Coletor
const coletor = document.querySelector('.coletor');
if (coletor) {
  const REGRAS = {
    papel: 'SE é papel ou papelão limpo e seco, ENTÃO vai para a lixeira azul.',
    plástico: 'SE é plástico limpo, ENTÃO vai para a lixeira vermelha.',
    vidro: 'SE é vidro, ENTÃO vai para a lixeira verde. Se estiver quebrado, peça ajuda a um adulto.',
    metal: 'SE é metal limpo, ENTÃO vai para a lixeira amarela.',
  };
  const OLEO = 'SE é óleo de cozinha usado, ENTÃO vai em garrafa fechada para o ponto de coleta. Nunca na pia.';
  const ELETRO = 'SE é pilha ou aparelho eletrônico, ENTÃO vai para um ponto de coleta próprio.';
  const RESIDUOS = [
    ['caderno velho', 'papel'], ['caixa de papelão limpa', 'papel'], ['jornal seco', 'papel'],
    ['garrafa PET vazia', 'plástico'], ['pote de iogurte lavado', 'plástico'], ['frasco de xampu vazio', 'plástico'],
    ['pote de geleia de vidro', 'vidro'], ['garrafa de vidro', 'vidro'],
    ['latinha de alumínio', 'metal'], ['lata de milho lavada', 'metal'],
    ['óleo de cozinha usado', 'ponto', OLEO], ['pilha gasta', 'ponto', ELETRO], ['celular quebrado', 'ponto', ELETRO],
  ];
  const botoes = [...coletor.querySelectorAll('[data-destino]')];
  const nome = document.getElementById('residuo');
  const regra = document.getElementById('regra');
  let atual = 0;
  const limpar = () => botoes.forEach((b) => b.setAttribute('aria-pressed', false));
  botoes.forEach((b) => b.addEventListener('click', () => {
    limpar();
    b.setAttribute('aria-pressed', true);
    const [, destino, propria] = RESIDUOS[atual];
    regra.textContent = b.dataset.destino === destino
      ? `Acertou! ${propria || REGRAS[destino]}`
      : 'Ainda não. Olhe o material do resíduo e pense se ele precisa de cuidado especial.';
  }));
  document.getElementById('proximo').addEventListener('click', () => {
    const antes = atual;
    while (atual === antes) atual = Math.floor(Math.random() * RESIDUOS.length);
    [nome.textContent] = RESIDUOS[atual];
    limpar();
    regra.textContent = 'Toque em um destino.';
  });
  limpar();
  coletor.hidden = false;
}

// Desafio das planificações do cubo
const cubo = document.querySelector('.cubo');
if (cubo) {
  const FIGURAS = '0100/1111/0010 0100/1111/0100 1000/1110/0011 1000/1111/0001 1000/1111/0010 1000/1111/0100 1000/1111/1000 1100/0110/0011 1100/0111/0010 1100/0111/0100 11100/00111 111/111 11111/00100 1111/1001 1111/0110 1111/1100 110/111/100 1110/1011 1111/0100/0100 1100/0100/0111 11000/01111 101/111/010'.split(' ');
  const svg = document.getElementById('figura');
  const veredito = document.getElementById('veredito');
  let casas = [];
  let faces = [];
  let texto = '';

  // Rola um dado pela figura e anota qual face encosta em cada quadrado. Faces opostas somam 7.
  const rolar = (lista) => {
    const achar = (x, y) => lista.findIndex((c) => c[0] === x && c[1] === y);
    const estado = [];
    estado[0] = [1, 2, 3];
    const fila = [0];
    while (fila.length) {
      const i = fila.pop();
      const [x, y] = lista[i];
      const [baixo, norte, leste] = estado[i];
      [[x + 1, y, [leste, norte, 7 - baixo]], [x - 1, y, [7 - leste, norte, baixo]],
        [x, y - 1, [norte, 7 - baixo, leste]], [x, y + 1, [7 - norte, baixo, leste]]].forEach(([a, b, novo]) => {
        const k = achar(a, b);
        if (k >= 0 && !estado[k]) { estado[k] = novo; fila.push(k); }
      });
    }
    return estado.map((e) => e[0]);
  };
  const desenhar = (mostrar) => {
    const lado = 44;
    const largura = (Math.max(...casas.map((c) => c[0])) + 1) * lado;
    const altura = (Math.max(...casas.map((c) => c[1])) + 1) * lado;
    svg.innerHTML = casas.map(([x, y], i) => {
      const px = (268 - largura) / 2 + x * lado;
      const py = (268 - altura) / 2 + y * lado;
      const repete = mostrar && faces.filter((f) => f === faces[i]).length > 1;
      return `<rect x="${px}" y="${py}" width="${lado}" height="${lado}"${repete ? ' class="repete"' : ''}/>`
        + (mostrar ? `<text x="${px + lado / 2}" y="${py + lado / 2}">${faces[i]}</text>` : '');
    }).join('');
  };
  const sortear = () => {
    const antes = texto;
    while (texto === antes) texto = FIGURAS[Math.floor(Math.random() * FIGURAS.length)];
    casas = [];
    texto.split('/').forEach((linha, y) => [...linha].forEach((q, x) => { if (q === '1') casas.push([x, y]); }));
    for (let i = Math.floor(Math.random() * 4); i > 0; i -= 1) {
      const alto = Math.max(...casas.map((c) => c[1]));
      casas = casas.map(([x, y]) => [alto - y, x]);
    }
    faces = rolar(casas);
    const linhas = [];
    casas.forEach(([x, y]) => { (linhas[y] = linhas[y] || []).push(x + 1); });
    svg.setAttribute('aria-label', `Figura com seis quadrados. ${linhas.map((l, i) => `Linha ${i + 1}: colunas ${l.sort().join(', ')}`).join('. ')}.`);
    desenhar(false);
    veredito.textContent = 'Escolha uma resposta.';
  };
  cubo.querySelectorAll('[data-fecha]').forEach((b) => b.addEventListener('click', () => {
    const fecha = new Set(faces).size === 6;
    const certo = (b.dataset.fecha === '1') === fecha;
    veredito.textContent = `${certo ? 'Acertou!' : 'Ainda não.'} ${fecha
      ? 'Fecha: cada quadrado vira uma face diferente, de 1 a 6.'
      : 'Não fecha: os quadrados amarelos com o mesmo número caem na mesma face, e sobra um buraco.'}`;
    desenhar(true);
  }));
  document.getElementById('nova-figura').addEventListener('click', sortear);
  sortear();
  cubo.hidden = false;
}
