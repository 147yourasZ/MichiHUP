const { response, request } = require('express');
const { Dato, Dispositivo } = require('../models');

const datosGet = async (req = request, res = response) => {
    try {
        const { limite = 50, desde = 0, sensor_uuid } = req.query;
        const query = sensor_uuid ? { sensor_uuid } : {};
        const [total, datos] = await Promise.all([
            Dato.countDocuments(query),
            Dato.find(query)
                .skip(Number(desde))
                .limit(Number(limite))
                .sort({ fecha_insercion: -1 })
        ]);
        res.json({ total, datos });
    } catch (error) {
        console.error(error);
        res.status(500).json({ msg: 'Error al obtener los datos' });
    }
};

const datosPost = async (req, res = response) => {
    try {
        const payload = req.body;
        if (!payload || typeof payload !== 'object') {
            return res.status(400).json({ msg: 'Payload inválido' });
        }
        const { dispositivo_uuid, ...mediciones } = payload;

        if (dispositivo_uuid) {
            const dispositivoExiste = await Dispositivo.findOne({ uuid: dispositivo_uuid });
            if (!dispositivoExiste) {
                return res.status(404).json({ msg: `Dispositivo ${dispositivo_uuid} no registrado` });
            }
        }

        const operaciones = [];
        const errores = [];

        for (const [nombreClave, objeto] of Object.entries(mediciones)) {
            if (!objeto || !objeto.uuid) {
                errores.push(`${nombreClave}: falta UUID`);
                continue;
            }
            const sensor_uuid = objeto.uuid;
            const dispositivoConSensor = await Dispositivo.findOne({ 'sensores.uuid': sensor_uuid });
            if (!dispositivoConSensor) {
                errores.push(`${nombreClave} (${sensor_uuid}): sensor no registrado en ningún dispositivo`);
                continue;
            }

            const nuevoDato = { sensor_uuid };
            if ('value' in objeto) nuevoDato.valor = Number(objeto.value);
            if ('state' in objeto) nuevoDato.estado = Boolean(objeto.state);

            if (!('value' in objeto) && !('state' in objeto)) {
                errores.push(`${nombreClave} (${sensor_uuid}): debe contener 'value' o 'state'`);
                continue;
            }

            operaciones.push(new Dato(nuevoDato).save());
        }

        const resultados = await Promise.allSettled(operaciones);
        const insertados = resultados.filter(r => r.status === 'fulfilled').length;
        const fallos = resultados.filter(r => r.status === 'rejected').length;

        res.status(201).json({
            msg: `Procesadas ${Object.keys(mediciones).length} claves. Insertados: ${insertados}, fallos: ${fallos}`,
            detalles: errores.length ? errores : undefined,
            totalInsertados: insertados
        });
    } catch (error) {
        console.error(error);
        res.status(500).json({ msg: 'Error interno al procesar los datos' });
    }
};

module.exports = {
    datosGet,
    datosPost
};
