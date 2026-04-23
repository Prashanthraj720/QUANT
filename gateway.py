import urllib.request
import json
from http.server import BaseHTTPRequestHandler, HTTPServer
import urllib.parse

class Gateway(BaseHTTPRequestHandler):
    def log_message(self, format, *args):
        pass # Keep terminal clean

    def do_GET(self):
        if self.path.startswith("/quote"):
            query = urllib.parse.urlparse(self.path).query
            params = urllib.parse.parse_qs(query)
            
            if "symbol" in params:
                symbol = params["symbol"][0]
                url = f"https://query1.finance.yahoo.com/v8/finance/chart/{symbol}"
                req = urllib.request.Request(url, headers={'User-Agent': 'Mozilla/5.0'})
                try:
                    with urllib.request.urlopen(req) as response:
                        data = json.loads(response.read().decode())
                        price = data["chart"]["result"][0]["meta"]["regularMarketPrice"]
                        
                        self.send_response(200)
                        self.send_header("Content-type", "application/json")
                        self.send_header("Access-Control-Allow-Origin", "*")
                        self.end_headers()
                        self.wfile.write(f'{{"price": {price}}}'.encode())
                        print(f"[GATEWAY] 🟢 Fetched {symbol}: ${price}")
                        return
                except Exception as e:
                    print(f"[GATEWAY] 🔴 Error fetching {symbol}")
        
        self.send_response(400)
        self.end_headers()

print("=========================================")
print(" 🐍 Python Market Data Gateway Started")
print(" Listening for C++ engine on port 5000...")
print("=========================================")
HTTPServer(('localhost', 5000), Gateway).serve_forever()