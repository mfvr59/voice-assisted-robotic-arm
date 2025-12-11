# Web app server for communicating with HC-06 Bluetooth module
# See the reference example at: https://bleuio.medium.com/building-ble-web-application-with-python-flask-and-bleuio-429b7a4ccf35
# For information on PySerial, see: https://pyserial.readthedocs.io/en/latest/pyserial.html
from flask import Flask, request, jsonify, send_from_directory
from flask_cors import CORS
import serial
import serial.tools.list_ports
import os
import time
import sys

app = Flask(__name__, static_folder='.', static_url_path='')
CORS(app)

serial_connection = None
is_connected = False
port_name = None

BAUD_RATE = 9600
TARGET_NAMES = ['benfrey'] 

@app.route('/')
def index():
    return send_from_directory('.', 'index.html')

@app.route('/connect', methods=['POST'])
def connect():
    global serial_connection, is_connected, port_name
    
    if serial_connection and serial_connection.is_open:
        serial_connection.close()
    
    data = request.get_json() or {}
    requested_port = data.get('port')
    
    candidates = []
    
    if requested_port:
            candidates.append(requested_port)
    else:
        ports = serial.tools.list_ports.comports()
        for p in ports:
            info_str = (f"{p.device} {p.description}").lower()
            
            if 'rfcomm' in info_str: # linux with rfcomm bindings
                candidates.append(p.device)
                
    if not candidates:
        return jsonify({'error': 'Device not found in serial ports'}), 400

    target_port = candidates[0]
    print(f"Attempting connection to: {target_port}")

    try:
        serial_connection = serial.Serial(
            port=target_port,
            baudrate=BAUD_RATE,
            timeout=1,
            write_timeout=2,
            xonxoff=False,
            rtscts=False,
            dsrdtr=False
        )
            
        # Critical wait time for Bluetooth negotiation
        time.sleep(1.5) 
        
        serial_connection.reset_input_buffer()
        serial_connection.reset_output_buffer()

        is_connected = True
        port_name = target_port
        
        print(f"Connected to {target_port}")
        return jsonify({'success': True, 'message': f'Connected to {target_port}'})

    except serial.SerialException as e:
        print(f"Serial Error: {e}")
        if "Resource busy" in str(e):
             return jsonify({'error': 'Port is busy.'}), 500
        return jsonify({'error': str(e)}), 500
    except Exception as e:
        print(f"Error: {e}")
        return jsonify({'error': str(e)}), 500

@app.route('/send', methods=['POST'])
def send():
    global serial_connection
    if not is_connected or not serial_connection:
        return jsonify({'error': 'Not connected'}), 400
    
    data = request.get_json()
    text_to_send = str(data.get('integer', '')) if 'integer' in data else data.get('text', '')
    
    if not text_to_send:
        return jsonify({'error': 'No data provided'}), 400
    
    try:
        message = f"{text_to_send}\n" 
        payload = message.encode('utf-8')
        
        serial_connection.write(payload)
        serial_connection.flush()
        
        print(f"Sent: {message.strip()}")
        return jsonify({'success': True, 'sent': message})
        
    except Exception as e:
        print(f"Send Failed: {e}")
        return jsonify({'error': str(e)}), 500

@app.route('/disconnect', methods=['POST'])
def disconnect():
    global serial_connection, is_connected
    if serial_connection and serial_connection.is_open:
        serial_connection.close()
    is_connected = False
    return jsonify({'success': True})

if __name__ == '__main__':
    print("HC-06 SERVER")
    print("INSTRUCTIONS:")
    print("1) Open Settings -> Bluetooth")
    print("2) Find 'benfrey'")
    print("3) Ensure it is paired but not connected (The Python script must initiate the connection)")
    app.run(host='0.0.0.0', port=8000, debug=False)