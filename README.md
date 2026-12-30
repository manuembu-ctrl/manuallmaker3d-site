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
| `?v=7` nas páginas | Ao mudar `style.css` ou `site.js`, troque o número em todas as páginas, para o navegador não usar a versão antiga guardada |
| `site.js` | Filtro de projetos, vídeo na página e os desafios binário, do xadrez, do Super Coletor e das planificações do cubo |
| `arquivos/` | Material para baixar, uma pasta por projeto |
| `arquivos/bip-1/` | Peças, programas, atividades e circuitos do BIP_1. Ao mudar um arquivo, refaça também o ZIP da pasta |
| `imagens/` e `fontes/` | Fotos do site e fonte Poppins (licença em `fontes/LICENSE`) |
| `_headers` | Regras de segurança e cache do Cloudflare Pages |
| `google87a649045b840be5.html` | Verificação do Google Search Console. Não apague |
| `LICENSE` | Texto completo da licença Creative Commons BY-NC-SA 4.0 |

## Licença

Os materiais próprios do Manu All Maker 3D (textos, atividades, programas, peças e fotos) usam a licença
[Creative Commons BY-NC-SA 4.0](https://creativecommons.org/licenses/by-nc-sa/4.0/deed.pt-br):
pode usar, copiar e adaptar sem fins comerciais, com crédito a "Manoel Santos, canal Manu_All_Maker",
compartilhando as adaptações com a mesma licença.

Não entram nesta licença:

- `arquivos/bip-1/pecas-bip/` e as imagens `conceito-*.jpg` e `bipeco-*.jpg`, do Setor de Tecnologia e Inovação da Secretaria Municipal de Educação de Embu das Artes;
- os modelos 3D de outros autores que aparecem nas imagens `escola-ciencias.jpg`, `escola-tutancamon.jpg`, `escola-nefertiti.jpg` e `escola-mapa.jpg`;
- a imagem `cartao-embaixador.jpg`, com o retrato de Manoel Santos e as marcas do Ministério da Educação e das universidades;
- as imagens `super-coletor-*.jpg` e `mascote-*.jpg`, o vídeo em `videos/`, o personagem Super Coletor e os mascotes das escolas, da Secretaria de Educação de Embu das Artes e da Embu Ecológica (Grupo Enob);
- a fonte Poppins, em `fontes/`, que tem licença própria;
- os jogos da Lilibô e os modelos 3D de outros autores, que o site só indica por link.
