import mqtt from "mqtt"

export default function handler(req, res){
    if(req.method !== 'POST'){
        return res.status(405).json({error: 'Metodo no permitido'});
    }

    const { accion, payload, password} = req.body;

    if(password !== process.env.ADMIN_PASSWORD){
        return res.status(401).json({ error: 'Contraseña incorrecta'});
    }

    const TOPICS = {
        BOMBA: "riego/juicykun/bomba",
        CONFIG: "riego/juicykun/config"
    };

    const client = mqtt.connect({
        host: 'broker.emqx.io',
        port: 8083, 
        protocol: 'mqtt'
    });

    client.on('connect', () =>{
        let topicDestino = "";
        let mensaje = "";
        let options = {};

        if (accion === 'TOGGLE_BOMBA') {
            topicDestino = TOPICS.BOMBA;
            mensaje = payload; // 
        } 
        else if (accion === 'GUARDAR_CONFIG') {
            topicDestino = TOPICS.CONFIG;
            mensaje = JSON.stringify(payload); 
            options = { retain: true }; 
        }

        client.publish(topicDestino, mensaje, options, (err) =>{
            client.end();
            
            if (err) {
                return res.status(500).json({ error: 'Error al publicar en MQTT' });
            }

            return res.status(200).json({ status: 'Orden enviada', accion, mensaje });
        });
    });
}