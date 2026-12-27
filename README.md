# DARKFORG3X

**0.9.5 · D4RKBYT3X · Windows x64**

Launcher em português com monitoramento de desempenho, diagnóstico de dependências e dois testes gráficos independentes em Direct3D 11 e 12.

[Baixar a versão 0.9.5](https://github.com/D4RKBYT3X/DARKFORG3X/releases/tag/v0.9.5) · [Informar um problema](https://github.com/D4RKBYT3X/DARKFORG3X/issues)

## Primeiros passos

1. Extraia o ZIP em uma pasta com permissão de escrita. Mantenha a pasta Lab ao lado de DARKFORG3X.exe.
2. Abra DARKFORG3X.exe. Use **D3D11** ou **D3D12** para testar o renderizador. Pressione Esc para sair do teste.
3. Em **Selecionar executável**, escolha um aplicativo de confiança. Use **Diagnóstico** para conferir as dependências antes de iniciar.
4. Durante a sessão, **Fechar jogo** pede confirmação e solicita o encerramento normal. Salve antes de sair.

## Painel de desempenho

O launcher lê FPS e tempo por quadro da janela ou dos registros do motor compatível. Um traço indica ausência de leitura recente. A sessão mede o tempo do processo. A memória livre e total da GPU depende da disponibilidade do NVML no driver NVIDIA.

## Compatibilidade e limites

O pacote inclui o launcher, seu núcleo e o laboratório gráfico. Não inclui jogos, arquivos da Rockstar Games, VODKA, bibliotecas de terceiros, saves ou caches. A integração opcional foi desenvolvida para VODKA 0.9.2, de skuza e colaboradores. Ela depende de uma instalação separada compatível e de arquivos que você tenha autorização para usar.

O perfil dessa integração usa saída 1920 × 1080, DLSS Equilibrado, meta de 30 FPS e geração de quadros desligada. O desempenho varia conforme o hardware e a cena. A versão pública grava o cache em Cache ao lado do launcher. Dados e registros ficam na pasta de instalação. Não publique registros sem revisar caminhos e informações pessoais.

## Compilação

Use Windows x64, .NET Framework 4.8 e o Developer PowerShell do Visual Studio com MSVC x64, C++17 e Windows SDK. Execute **.\build.ps1** na raiz. O script valida o orçamento de memória e gera os binários em dist. CoreChecks.exe é usado apenas para testes.

## Créditos

DARKFORG3X por **D4RKBYT3X**. Projeto independente, sem vínculo com a Rockstar Games ou a Take-Two. As marcas pertencem aos respectivos titulares.

## Direitos autorais

© 2026 D4RKBYT3X. Todos os direitos reservados. Este repositório não concede licença de reutilização, modificação ou redistribuição do código próprio. Os componentes externos seguem seus próprios termos.
