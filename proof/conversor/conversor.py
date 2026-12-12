#!/usr/bin/env python3
"""conversor.py - converte hexadecimal para binario e vice-versa.

Interface minima com dois campos: o que se digita em um aparece no outro.
O hexadecimal aceita 0x, espacos e sublinhados. O binario sai agrupado de
quatro em quatro bits, para casar com os nibbles do hexadecimal. Uma opcao
mostra o binario na ordem inversa (bit 0 primeiro) sem mudar o valor.

Uso:
    python3 conversor.py             abre a janela
    python3 conversor.py --selftest  confere as conversoes, sem abrir janela

A janela usa PySide6.
"""

import sys

HEX = "0123456789abcdef"
BIN = "01"

# PySide6 e' opcional: se faltar, o --selftest continua rodando em
# qualquer maquina, porque so a janela depende do Qt.
try:
    from PySide6.QtGui import QFont
    from PySide6.QtWidgets import (
        QApplication,
        QCheckBox,
        QGridLayout,
        QLabel,
        QLineEdit,
        QVBoxLayout,
        QWidget,
    )
except ImportError:
    QWidget = object


# ---------------------------------------------------------------------
# conversao
# ---------------------------------------------------------------------

def agrupar(bits, tamanho, separador):
    """Corta uma string em blocos: '11010010' -> '1101 0010'."""
    return separador.join(bits[i:i + tamanho]
                          for i in range(0, len(bits), tamanho))


def inverter_ordem(texto):
    """Inverte a ordem dos bits, mantendo o agrupamento de quatro.

    '1101 0010' vira '0100 1011'. Espacos e sublinhados sao ignorados.
    A largura e' preservada, inclusive os zeros a esquerda.
    """
    bits = texto.replace(" ", "").replace("_", "")
    return agrupar(bits[::-1], 4, " ")


def hex_para_bin(texto):
    """Converte o hexadecimal digitado para binario agrupado.

    Cada digito hexadecimal vira quatro bits, entao a largura da entrada
    e' mantida: '0x10' devolve '0001 0000'.
    """
    t = texto.strip().lower().replace(" ", "").replace("_", "")
    if t.startswith("0x"):
        t = t[2:]
    if not t:
        raise ValueError("digite um valor hexadecimal")
    if any(c not in HEX for c in t):
        raise ValueError("hexadecimal aceita apenas 0-9 e A-F")
    bits = "".join(format(int(c, 16), "04b") for c in t)
    return agrupar(bits, 4, " ")


def bin_para_hex(texto):
    """Converte o binario digitado para hexadecimal.

    Completa a esquerda ate um multiplo de quatro bits, porque cada
    digito hexadecimal precisa de quatro: '101' devolve '5'.
    """
    t = texto.strip().replace(" ", "").replace("_", "")
    if not t:
        raise ValueError("digite um valor binário")
    if any(c not in BIN for c in t):
        raise ValueError("binário aceita apenas 0 e 1")
    resto = len(t) % 4
    if resto:
        t = "0" * (4 - resto) + t
    return "".join(format(int(t[i:i + 4], 2), "X")
                   for i in range(0, len(t), 4))


# ---------------------------------------------------------------------
# janela
# ---------------------------------------------------------------------

class Conversor(QWidget):
    """Dois campos que se atualizam um ao outro."""

    def __init__(self):
        super().__init__()
        self.setWindowTitle("Conversor hexadecimal / binário")
        self._sincronizando = False
        self._ordem_inversa = False

        fonte = QFont("Monospace")
        fonte.setStyleHint(QFont.StyleHint.TypeWriter)
        fonte.setPointSize(12)

        self.campo_hex = QLineEdit()
        self.campo_bin = QLineEdit()
        for campo, dica in ((self.campo_hex, "ex.: 0xD2"),
                            (self.campo_bin, "ex.: 1101 0010")):
            campo.setFont(fonte)
            campo.setPlaceholderText(dica)
            campo.setClearButtonEnabled(True)

        self.botao_ordem = QCheckBox("Inverter ordem dos bits (0→7)")
        self.botao_ordem.setToolTip(
            "Mostra o binário do bit menos significativo para o mais "
            "significativo. A conversão para hexadecimal não muda.")

        self.estado = QLabel("Digite em qualquer um dos campos.")
        self.estado.setWordWrap(True)

        grade = QGridLayout()
        grade.addWidget(QLabel("Hexadecimal"), 0, 0)
        grade.addWidget(self.campo_hex, 0, 1)
        grade.addWidget(QLabel("Binário"), 1, 0)
        grade.addWidget(self.campo_bin, 1, 1)
        grade.addWidget(self.botao_ordem, 2, 0, 1, 2)
        grade.setColumnStretch(1, 1)

        dica = QLabel("O hexadecimal aceita 0x, espaços e sublinhados. "
                      "O binário sai em grupos de quatro bits. "
                      "A opção de ordem inversa mostra os bits de 0 a 7.")
        dica.setWordWrap(True)
        dica.setEnabled(False)

        corpo = QVBoxLayout()
        corpo.setContentsMargins(14, 14, 14, 14)
        corpo.setSpacing(8)
        corpo.addLayout(grade)
        corpo.addWidget(self.estado)
        corpo.addWidget(dica)
        self.setLayout(corpo)

        self.campo_hex.textEdited.connect(self._do_hex)
        self.campo_bin.textEdited.connect(self._do_bin)
        self.botao_ordem.toggled.connect(self._alternar_ordem)

        self.resize(560, 235)

    # -- os dois sentidos --------------------------------------------

    def _do_hex(self, texto):
        if self._sincronizando:
            return
        self._aplicar(texto, self.campo_hex, hex_para_bin, self.campo_bin,
                      inverter_saida=self._ordem_inversa)

    def _do_bin(self, texto):
        if self._sincronizando:
            return
        if self._ordem_inversa:
            texto = inverter_ordem(texto)
        self._aplicar(texto, self.campo_bin, bin_para_hex, self.campo_hex)

    def _alternar_ordem(self, ativo):
        """Troca a ordem exibida sem mudar o valor convertido."""
        self._ordem_inversa = ativo
        texto_hex = self.campo_hex.text().strip()
        texto_bin = self.campo_bin.text().strip()
        if texto_hex:
            try:
                normal = hex_para_bin(texto_hex)
            except ValueError:
                normal = None
            if normal is not None:
                self._sincronizando = True
                self.campo_bin.setText(
                    inverter_ordem(normal) if ativo else normal)
                self._sincronizando = False
                return
        if texto_bin:
            self._sincronizando = True
            self.campo_bin.setText(inverter_ordem(texto_bin))
            self._sincronizando = False

    def _aplicar(self, texto, origem, conversao, destino, inverter_saida=False):
        """Converte para o outro campo, evitando o laco de sinais."""
        # os dois campos voltam ao normal antes de qualquer marcacao
        self.campo_hex.setStyleSheet("")
        self.campo_bin.setStyleSheet("")
        if not texto.strip():
            self._sincronizando = True
            destino.clear()
            self._sincronizando = False
            self.estado.setText("Digite em qualquer um dos campos.")
            self.estado.setStyleSheet("")
            return
        try:
            resultado = conversao(texto)
        except ValueError as erro:
            self._sincronizando = True
            destino.clear()
            self._sincronizando = False
            origem.setStyleSheet("border: 1px solid #d9534f;")
            self.estado.setText(str(erro))
            self.estado.setStyleSheet("color: #d9534f; font-weight: bold;")
            return
        if inverter_saida:
            resultado = inverter_ordem(resultado)
        self._sincronizando = True
        destino.setText(resultado)
        self._sincronizando = False
        # self.estado.setText("Conversão conferida.")
        self.estado.setStyleSheet("")


def abrir_janela():
    app = QApplication(sys.argv)
    janela = Conversor()
    janela.show()
    return app.exec()


# ---------------------------------------------------------------------
# conferencia sem interface
# ---------------------------------------------------------------------

def _casos():
    """Pares (entrada, saida esperada) e o sentido de cada um."""
    return [
        (hex_para_bin, "A", "1010"),
        (hex_para_bin, "0xA", "1010"),
        (hex_para_bin, "0x10", "0001 0000"),
        (hex_para_bin, "0x30", "0011 0000"),
        (hex_para_bin, "D2", "1101 0010"),
        (hex_para_bin, "C2", "1100 0010"),
        (hex_para_bin, "E2", "1110 0010"),
        (hex_para_bin, "0", "0000"),
        (hex_para_bin, "F", "1111"),
        (hex_para_bin, "d2", "1101 0010"),
        (hex_para_bin, "0x0f_ff", "0000 1111 1111 1111"),
        (bin_para_hex, "1010", "A"),
        (bin_para_hex, "11010010", "D2"),
        (bin_para_hex, "1101 0010", "D2"),
        (bin_para_hex, "101", "5"),
        (bin_para_hex, "0000", "0"),
        (bin_para_hex, "1 1111 1111", "1FF"),
        (bin_para_hex, "1110_0010", "E2"),
        (inverter_ordem, "1101 0010", "0100 1011"),
        (inverter_ordem, "1010", "0101"),
        (inverter_ordem, "0001 0000", "0000 1000"),
    ]


def _recusas():
    """Entradas que precisam levantar ValueError."""
    return [
        (hex_para_bin, "G"),
        (hex_para_bin, ""),
        (hex_para_bin, "0x"),
        (bin_para_hex, "102"),
        (bin_para_hex, ""),
        (bin_para_hex, "10 12"),
    ]


def selftest():
    falhas = 0

    print("conversoes")
    for funcao, entrada, esperado in _casos():
        obtido = funcao(entrada)
        marca = "ok " if obtido == esperado else "ERRO"
        if obtido != esperado:
            falhas += 1
        print("  %s %-14r -> %-24r esperado %r"
              % (marca, entrada, obtido, esperado))

    print("entradas invalidas")
    for funcao, entrada in _recusas():
        try:
            obtido = funcao(entrada)
        except ValueError as erro:
            print("  ok  %-10r recusada (%s)" % (entrada, erro))
            continue
        falhas += 1
        print("  ERRO %-10r aceita, devolveu %r" % (entrada, obtido))

    print("ida e volta nos 256 bytes")
    for valor in range(256):
        texto = "%02X" % valor
        if bin_para_hex(hex_para_bin(texto)) != texto:
            falhas += 1
            print("  ERRO %s nao voltou igual" % texto)

    print("ordem inversa nos 256 bytes")
    for valor in range(256):
        normal = hex_para_bin("%02X" % valor)
        if inverter_ordem(inverter_ordem(normal)) != normal:
            falhas += 1
            print("  ERRO %02X nao voltou igual" % valor)
        if bin_para_hex(inverter_ordem(inverter_ordem(normal))) != "%02X" % valor:
            falhas += 1
            print("  ERRO %02X nao converteu de volta" % valor)

    if falhas:
        print("\n%d caso(s) com problema." % falhas)
        return 1
    print("\nTodos os casos conferem.")
    return 0


# ---------------------------------------------------------------------

def main():
    if "--selftest" in sys.argv[1:]:
        return selftest()
    if QWidget is object:
        print("PySide6 nao encontrado. Instale o pacote do Qt para Python "
              "ou rode com --selftest.")
        return 2
    return abrir_janela()


if __name__ == "__main__":
    sys.exit(main())
