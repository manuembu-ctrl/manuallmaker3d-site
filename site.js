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
