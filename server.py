import subprocess
from flask import Flask, request, jsonify
from flask_cors import CORS

app = Flask(__name__)
CORS(app)

@app.route('/get-move', methods=['POST'])
def handleGet():
    try:
        data = request.json
        state = data['state'] # type: ignore
        process = subprocess.run(
            ['./output/useme'],
            input=(state+'\n'),
            capture_output=True,
            text=True,
            timeout=5
        )
        bot_move = process.stdout.strip()
        if process.stderr:
            print(f"C++ Error: {process.stderr}")
            return jsonify({"Error": process.stderr}), 500
        return jsonify({"bot_move": bot_move})
    except Exception as e:
        print(f"Server Error: {e}")
        return jsonify({"Error": str(e)}), 500

if __name__ == '__main__':
    app.run(debug=True, port=5000)