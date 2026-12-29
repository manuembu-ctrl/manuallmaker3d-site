# Manu All Maker 3D

Site oficial do canal [@Manu_All_Maker](https://www.youtube.com/@Manu_All_Maker): https://manuallmaker3d.com.br

São páginas HTML simples, sem etapa de montagem. O site está hospedado no Cloudflare Pages.

## Como atualizar

**Adicionar um projeto.** Abra `projetos.html`, copie um bloco `<li class="cartao">…</li>` e cole no começo da lista.
Troque o código do vídeo (as letras depois de `v=` no endereço do YouTube, usadas em dois lugares), o tempo, o título, o texto e o tema.
Temas aceitos em `data-tema`: `robotica`, `conserto`, `escola`, `digital`, `ferramentas`.

**Adicionar um arquivo para baixar.** Envie para `arquivos/nome-do-projeto/`, sem espaços nem acentos no nome,
e copie um item da lista em `downloads.html`. O limite é de 25 MB por arquivo.

**Adicionar uma página.** Copie `mini-bip.html`, troque título, descrição, endereço `canonical` e `og:url`, e inclua a página em `sitemap.xml`.

## O que é cada coisa

| Arquivo | Para que serve |
| --- | --- |
| `style.css` | Cores, fonte e layout de todas as páginas |
| `site.js` | Filtro de projetos, vídeo na página e desafio binário |
| `arquivos/` | Material para baixar, uma pasta por projeto |
| `arquivos/bip-1/` | Peças, programas, atividades e circuitos do BIP_1. Ao mudar um arquivo, refaça também o ZIP da pasta |
| `imagens/` e `fontes/` | Fotos do site e fonte Poppins (licença em `fontes/LICENSE`) |
| `_headers` | Regras de segurança e cache do Cloudflare Pages |
| `google87a649045b840be5.html` | Verificação do Google Search Console. Não apague |
