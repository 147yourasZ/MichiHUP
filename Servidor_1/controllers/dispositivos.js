const { response, request } = require('express');
const { Dispositivo } = require('../models');
const crypto = require('crypto');

const dispositivosGet = async (req = request, res = response) => {
    try {
        const { limite = 10, desde = 0 } = req.query;
        const [total, dispositivos] = await Promise.all([
            Dispositivo.countDocuments(),
            Dispositivo.find()
                .skip(Number(desde))
                .limit(Number(limite))
        ]);
        res.json({ total, dispositivos });
    } catch (error) {
        console.error(error);
        res.status(500).json({ msg: 'Error al obtener los dispositivos' });
    }
};

const dispositivosPost = async (req, res = response) => {
    try {
        const { nombre, serie, uuid, sensores } = req.body;   // <-- ahora sí tomamos uuid
        
        // Si no se provee uuid, el modelo usará el default (aleatorio). 
        // Si se provee, se usará ese.
        const dispositivoData = { nombre, serie, sensores: sensores || [] };
        if (uuid) dispositivoData.uuid = uuid;

        const dispositivo = new Dispositivo(dispositivoData);
        await dispositivo.save();
        res.status(201).json({ dispositivo });
    } catch (error) {
        console.error(error);
        res.status(400).json({
            msg: 'Error al crear el dispositivo. Verifique que la serie y los UUIDs sean únicos.',
            error: error.message
        });
    }
};

const dispositivosPut = async (req, res = response) => {
    try {
        const { id } = req.params;
        const { _id, uuid, ...resto } = req.body;
        const dispositivo = await Dispositivo.findByIdAndUpdate(id, resto, { new: true });
        if (!dispositivo) {
            return res.status(404).json({ msg: 'Dispositivo no encontrado' });
        }
        res.json({ dispositivo });
    } catch (error) {
        console.error(error);
        res.status(400).json({ msg: 'Error al actualizar el dispositivo' });
    }
};

const dispositivosPatch = (req, res = response) => {
    res.json({ msg: 'patch API - dispositivosPatch' });
};

const dispositivosDelete = async (req, res = response) => {
    try {
        const { id } = req.params;
        const dispositivo = await Dispositivo.findByIdAndDelete(id);
        if (!dispositivo) {
            return res.status(404).json({ msg: 'Dispositivo no encontrado' });
        }
        res.json({ msg: 'Dispositivo eliminado', dispositivo });
    } catch (error) {
        console.error(error);
        res.status(400).json({ msg: 'Error al eliminar el dispositivo' });
    }
};

module.exports = {
    dispositivosGet,
    dispositivosPost,
    dispositivosPut,
    dispositivosPatch,
    dispositivosDelete
};
