// Frontend completo em UM único arquivo: HTML + CSS + JavaScript.
// É enviado ao navegador quando ele acessa http://192.168.4.1/
// Todo o texto entre as marcas "rawliteral" é o conteúdo da página.
const char PAGINA_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-br">
<head>
    <meta charset="utf-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>Sequencer - HOEF Synth</title>
    <style>
        * {
            box-sizing: border-box;
        }
        body {
            margin: 0 auto;
            max-width: 480px;
            padding: 12px;
            font-family: system-ui, Arial, sans-serif;
            background: #f2f4f7;
            color: #1c1e21;
        }
        .topo {
            display: flex;
            justify-content: space-between;
            align-items: center;
            margin-bottom: 12px;
        }
        h1 {
            font-size: 1.2rem;
            margin: 0;
        }
        /* Indicador de conexão: vermelho = desconectado, verde = conectado */
        #status {
            padding: 4px 10px;
            border-radius: 12px;
            font-size: 0.85rem;
            color: #fff;
            background: #d93025;
        }
        #status.online {
            background: #188038;
        }
        /* Uma linha = um seletor */
        .linha {
            display: flex;
            align-items: center;
            gap: 8px;
            padding: 10px;
            margin-bottom: 8px;
            border-radius: 12px;
            background: #fff;
            box-shadow: 0 1px 3px rgba(0, 0, 0, 0.12);
        }
        .nome {
            flex: 1;
            font-weight: bold;
        }
        .valor {
            min-width: 52px;
            text-align: center;
            font-size: 1.4rem;
        }
        .linha.desativada .valor {
            opacity: 0.35;
        }
        /* valor "apagado" quando OFF */
        button {
            width: 48px;
            height: 48px;
            border: 0;
            border-radius: 10px;
            font-size: 1.4rem;
            color: #fff;
            background: #1a73e8;
            touch-action: manipulation;
            /* evita zoom com toques rápidos */
        }
        button:disabled {
            background: #b0b7c3;
        }
        input[type="range"] {
            flex: 1;
            min-width: 0;
            accent-color: #1a73e8;
        }
        /* Botão ON/OFF */
        button.chave {
            width: 64px;
            font-size: 0.9rem;
            font-weight: bold;
            background: #80868b;
        }
        button.chave.ligado {
            background: #188038;
        }
        @media (prefers-color-scheme: dark) {
            body {
                background: #121316;
                color: #e8eaed;
            }
            .linha {
                background: #1e2025;
                box-shadow: none;
            }
        }
    </style>
</head>
<body>
    <div class="topo">
        <h1>Sequencer - HOEF Synth</h1>
        <div id="status">● Desconectado</div>
    </div>
    <div id="lista"></div>
    <script>
        const NOTAS = [
            'A', 'A#', 'B', 'C', 'C#', 'D',
            'D#', 'E', 'F', 'F#', 'G', 'G#'
        ];
        const PRIMEIRA_NOTA = 'A';
        const PRIMEIRA_OITAVA = 4;
        const seletores = [];
        for (let i = 1; i <= 8; i++) {
            seletores.push({ nome: i, min: 0, max: 60, passo: 1, valor: 0, ativo: false });
        }
        seletores.push({ nome: "BPM", min: 30, max: 300, passo: 1, valor: 60, ativo: true });
        function salvar() {
            try {
                const dados = seletores.map(function (s) { return { valor: s.valor, ativo: s.ativo }; });
            } catch (e) { }
        }
        function criarLinha(s) {
            const linha = document.createElement("div");
            linha.className = "linha";
            linha.innerHTML = s.nome === "BPM"
                ? '<span class="nome">BPM</span><input type="range" min="30" max="300" step="1" style="flex:1"><span class="valor"></span>'
                : '<span class="nome">' + s.nome + '</span><button class="menos">-</button><span class="valor"></span><button class="mais">+</button><button class="chave"></button>';
            s.linha = linha;
            s.btnMenos = linha.querySelector(".menos");
            s.txtValor = linha.querySelector(".valor");
            s.btnMais = linha.querySelector(".mais");
            s.btnChave = linha.querySelector(".chave");
            if (s.nome === "BPM") {
                const slider = linha.querySelector("input");
                slider.value = s.valor;
                slider.oninput = function () {
                    s.valor = Number(this.value);
                    atualizarTela(s);
                    salvar();
                    enviar(s);
                };
            } else {
                s.btnMenos.onclick = function () { mudarValor(s, -1); };
                s.btnMais.onclick = function () { mudarValor(s, +1); };
                s.btnChave.onclick = function () {
                    s.ativo = !s.ativo;
                    atualizarTela(s);
                    salvar();
                    enviar(s);
                };
            }
            document.getElementById("lista").appendChild(linha);
            atualizarTela(s);
        }
        function mudarValor(s, direcao) {
            let novo = s.valor + direcao * s.passo;
            if (novo < s.min) novo = s.min;
            if (novo > s.max) novo = s.max;
            s.valor = novo;
            atualizarTela(s);
            salvar();
            enviar(s);
        }
        function converterNota(stepValue, firstNote, firstOctave) {
            const firstIdx = NOTAS.indexOf(firstNote);
            if (firstIdx === -1 || stepValue < 0 || stepValue > 60) {
                return null;
            }
            const idx = firstIdx + stepValue;
            return `${NOTAS[idx % 12]}${firstOctave + Math.floor(idx / 12)}`;
        }
        function atualizarTela(s) {
            if (s.nome === "BPM") {
                s.linha.querySelector("input").value = s.valor;
                s.txtValor.textContent = s.valor;
            } else {
                s.btnChave.textContent = s.ativo ? "ON" : "OFF";
                s.btnChave.classList.toggle("ligado", s.ativo);
                s.linha.classList.toggle("desativada", !s.ativo);
                s.btnMenos.disabled = !s.ativo || s.valor <= s.min;
                s.btnMais.disabled = !s.ativo || s.valor >= s.max;
                s.txtValor.textContent = converterNota(s.valor, PRIMEIRA_NOTA, PRIMEIRA_OITAVA);
            }
        }
        function mostrarStatus() {
            const el = document.getElementById("status");
            el.textContent = conectado ? "● Conectado" : "● Desconectado";
            el.className = conectado ? "online" : "";
        }
        let ws = null;
        let conectado = false;
        let ultimoPong = 0;
        function enviar(s) {
            if (!conectado) return;                       // sem conexão: o valor fica guardado
            const valorEnviado = s.ativo ? s.valor : 0;   // desativado = 0
            try { ws.send(s.nome + "=" + valorEnviado); } catch (e) { }
        }
        function enviarTudo() {
            seletores.forEach(function (s) { enviar(s); });
        }
        function conectar() {
            ws = new WebSocket("ws://" + location.hostname + ":81/");
            ws.onopen = function () {
                conectado = true;
                ultimoPong = Date.now();
                mostrarStatus();
                enviarTudo();                  // sincroniza o ESP32 ao conectar/reconectar
            };
            ws.onmessage = function (evento) {
                if (evento.data === "PONG") ultimoPong = Date.now();
            };
            ws.onclose = function () {
                conectado = false;
                mostrarStatus();
                setTimeout(conectar, 2000);    // tenta reconectar em 2 segundos
            };
        }
        setInterval(function () {
            if (!conectado) return;
            if (Date.now() - ultimoPong > 6000) {
                conectado = false;
                mostrarStatus();
                ws.onclose = null;             // evita reconexão duplicada
                ws.close();
                setTimeout(conectar, 500);
                return;
            }
            try { ws.send("PING"); } catch (e) { }
        }, 2000);
        // ===== 5) Início =====
        seletores.forEach(criarLinha);
        mostrarStatus();
        conectar();
    </script>
</body>
</html>
)rawliteral";
