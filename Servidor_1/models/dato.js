const { Schema, model } = require('mongoose');

const DatoSchema = Schema({
    sensor_uuid: {
        type: String,
        required: [true, 'El UUID del sensor es obligatorio']
    },
    valor: {
        type: Number
    },
    estado: {
        type: Boolean
    },
    fecha_insercion: {
        type: Date,
        default: Date.now
    }
});

DatoSchema.methods.toJSON = function() {
    const { __v, _id, ...dato } = this.toObject();
    return dato;
};

module.exports = model('Dato', DatoSchema);
