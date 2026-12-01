#!/usr/bin/env python3
"""Gmail OAuth desktop: connect/status/send. Requires Google Cloud OAuth Desktop JSON."""
import base64
import json
import os
import sys
import html
import re
from email.utils import make_msgid
from email.message import EmailMessage
from pathlib import Path

SCOPES = ["https://www.googleapis.com/auth/gmail.send", "https://www.googleapis.com/auth/userinfo.email", "openid"]
APP = Path(os.environ.get("LOCALAPPDATA", str(Path.home()))) / "COLTEC" / "SistemaBiblioteca"
TOKEN = APP / "gmail_token.json"
CLIENT = Path(__file__).resolve().with_name("client_secret.json")

# Importa dependências do Google e informa como instalá-las se faltarem.
def libraries():
    try:
        from google.oauth2.credentials import Credentials
        from google_auth_oauthlib.flow import InstalledAppFlow
        from google.auth.transport.requests import Request
        from googleapiclient.discovery import build
        return Credentials, InstalledAppFlow, Request, build
    except ImportError as exc:
        raise RuntimeError("Instale as bibliotecas: python -m pip install -r requirements-email.txt") from exc

# Recupera ou renova o token; abre o navegador somente quando solicitado.
def credentials(interactive=False):
    Credentials, InstalledAppFlow, Request, build = libraries()
    creds = None
    if TOKEN.exists():
        creds = Credentials.from_authorized_user_file(str(TOKEN), SCOPES)
    if creds and creds.expired and creds.refresh_token:
        creds.refresh(Request())
    if (not creds or not creds.valid) and interactive:
        if not CLIENT.exists():
            raise RuntimeError("Arquivo client_secret.json ausente. Baixe as credenciais OAuth Desktop no Google Cloud e coloque ao lado de gmail_oauth.py.")
        flow = InstalledAppFlow.from_client_secrets_file(str(CLIENT), SCOPES)
        creds = flow.run_local_server(port=0, open_browser=True, authorization_prompt_message="Autorize o Gmail no navegador: {url}")
    if not creds or not creds.valid:
        raise RuntimeError("Gmail não conectado. Use E-mail > Configurações > Conectar com Google.")
    APP.mkdir(parents=True, exist_ok=True)
    TOKEN.write_text(creds.to_json(), encoding="utf-8")
    if os.name == "nt":
        import subprocess
        subprocess.run(["icacls", str(TOKEN), "/inheritance:r", "/grant:r", f"{os.environ.get('USERNAME', '')}:F"], capture_output=True, check=False)
    return creds, build

# Corrige sequências reconhecíveis de texto com codificação incorreta.
def normalize_text(text):
    # Repair only recognizable UTF-8 sequences misread as Windows-1252/Latin-1.
    # Leave already-correct Unicode and unrelated characters unchanged.
    for _ in range(2):
        old = text
        def repair(match):
            value = match.group()
            for encoding in ("cp1252", "latin-1"):
                try:
                    return value.encode(encoding).decode("utf-8")
                except UnicodeError:
                    pass
            return value
        text = re.sub(r"[\u00c2-\u00df][\u0080-\u00bf\u0152\u0153\u0160\u0161\u0178\u017d\u017e\u0192\u02c6\u02dc\u2013-\u2026\u2030\u2039\u203a\u20ac\u2122]", repair, text)
        if old == text:
            break
    return text


# Monta versões texto e HTML da mensagem, com assinatura incorporada.
def make_message(data):
    message = EmailMessage()
    message["To"] = data["to"]
    message["Subject"] = normalize_text(data["subject"])
    body = normalize_text(data["body"])
    message.set_content(body + "\n\nSIBO — Sistema Integrado de Biblioteca e Organização", charset="utf-8")
    cid = make_msgid()
    banner = Path(__file__).resolve().parent / "assets" / "email_signature.png"
    image = banner.read_bytes()
    content = html.escape(body).replace("\n", "<br>\n")
    message.add_alternative(f'<html><body><div style="font-family:Arial,sans-serif;font-size:14px">{content}</div><div style="margin-top:24px"><img src="cid:{cid[1:-1]}" alt="SIBO — Sistema Integrado de Biblioteca e Organização" width="600" style="display:block;width:100%;max-width:600px;height:auto"></div></body></html>', subtype="html", charset="utf-8")
    message.get_payload()[-1].add_related(image, maintype="image", subtype="png", cid=cid, disposition="inline")
    return message


# Seleciona a ação solicitada pelo C++: consultar, conectar ou enviar.
def main():
    action = sys.argv[1] if len(sys.argv) > 1 else ""
    if action == "status":
        if not TOKEN.exists():
            return
        creds, build = credentials()
        profile = build("oauth2", "v2", credentials=creds, cache_discovery=False).userinfo().get().execute()
        print(profile["email"])
    elif action == "connect":
        creds, build = credentials(interactive=True)
        profile = build("oauth2", "v2", credentials=creds, cache_discovery=False).userinfo().get().execute()
        print(profile["email"])
    elif action == "send":
        creds, build = credentials()
        data = json.loads(sys.stdin.buffer.read().decode("utf-8"))
        if "@" not in data["to"]:
            raise ValueError("Destinatário inválido")
        message = make_message(data)
        raw = base64.urlsafe_b64encode(message.as_bytes()).decode("ascii")
        build("gmail", "v1", credentials=creds, cache_discovery=False).users().messages().send(userId="me", body={"raw": raw}).execute()
        print("Enviado")
    else:
        raise ValueError("Ação inválida")

if __name__ == "__main__":
    try:
        main()
    except Exception as exc:
        print(str(exc), file=sys.stderr)
        sys.exit(1)
