package expo.modules.stompflowusbmidi

import android.content.Context
import android.media.midi.MidiDevice
import android.media.midi.MidiDeviceInfo
import android.media.midi.MidiInputPort
import android.media.midi.MidiManager
import android.media.midi.MidiOutputPort
import android.media.midi.MidiReceiver
import android.os.Build
import android.os.Handler
import android.os.Looper
import expo.modules.kotlin.Promise
import expo.modules.kotlin.modules.Module
import expo.modules.kotlin.modules.ModuleDefinition
import java.io.IOException
import java.util.concurrent.ConcurrentHashMap

/**
 * Android's public MIDI service owns USB-MIDI enumeration and packet framing.
 * This module intentionally exposes MIDI 1.0 byte streams, not raw USB endpoints.
 */
class StompFlowUsbMidiModule : Module() {
  private data class Session(
    val device: MidiDevice,
    val inputPorts: MutableMap<Int, MidiInputPort>,
    val outputPorts: MutableMap<Int, MidiOutputPort>
  )

  private val sessions = ConcurrentHashMap<Int, Session>()
  private var midiManager: MidiManager? = null
  private val mainHandler = Handler(Looper.getMainLooper())

  private val deviceCallback = object : MidiManager.DeviceCallback() {
    override fun onDeviceAdded(info: MidiDeviceInfo) {
      if (info.type == MidiDeviceInfo.TYPE_USB) {
        sendEvent("onDeviceAdded", mapOf("device" to describeDevice(info)))
      }
    }

    override fun onDeviceRemoved(info: MidiDeviceInfo) {
      if (info.type == MidiDeviceInfo.TYPE_USB) {
        closeSession(info.id)
        sendEvent("onDeviceRemoved", mapOf("deviceId" to info.id))
      }
    }
  }

  override fun definition() = ModuleDefinition {
    Name("StompFlowUsbMidi")
    Events("onDeviceAdded", "onDeviceRemoved", "onMidiMessage")

    OnCreate {
      val context = appContext.reactContext
      midiManager = context?.getSystemService(Context.MIDI_SERVICE) as? MidiManager
      midiManager?.registerDeviceCallback(deviceCallback, mainHandler)
    }

    OnDestroy {
      midiManager?.unregisterDeviceCallback(deviceCallback)
      sessions.keys.toList().forEach { closeSession(it) }
      midiManager = null
    }

    Function("getDevices") {
      listUsbDevices().map { describeDevice(it) }
    }

    AsyncFunction("openDevice") { deviceId: Int, promise: Promise ->
      val manager = midiManager
      if (manager == null) {
        promise.reject("E_MIDI_UNAVAILABLE", "Android MIDI service is unavailable", null)
        return@AsyncFunction
      }

      val info = listUsbDevices().firstOrNull { it.id == deviceId }
      if (info == null) {
        promise.reject("E_MIDI_DEVICE_MISSING", "USB MIDI device is no longer connected", null)
        return@AsyncFunction
      }

      if (sessions.containsKey(deviceId)) {
        promise.resolve(mapOf("deviceId" to deviceId, "alreadyOpen" to true))
        return@AsyncFunction
      }

      manager.openDevice(info, { device ->
        if (device == null) {
          promise.reject("E_MIDI_OPEN", "Android could not open the selected MIDI device", null)
          return@openDevice
        }

        try {
          val inputs = mutableMapOf<Int, MidiInputPort>()
          val outputs = mutableMapOf<Int, MidiOutputPort>()

          val deviceInputPortNumbers = info.ports
            .filter { it.type == MidiDeviceInfo.PortInfo.TYPE_INPUT }
            .map { it.portNumber }
          for (portIndex in deviceInputPortNumbers) {
            val port = device.openInputPort(portIndex)
            if (port != null) inputs[portIndex] = port
          }

          val deviceOutputPortNumbers = info.ports
            .filter { it.type == MidiDeviceInfo.PortInfo.TYPE_OUTPUT }
            .map { it.portNumber }
          for (portIndex in deviceOutputPortNumbers) {
            val port = device.openOutputPort(portIndex)
            if (port != null) {
              val receiver = object : MidiReceiver() {
                override fun onSend(message: ByteArray, offset: Int, count: Int, timestamp: Long) {
                  val bytes = (offset until offset + count).map { message[it].toInt() and 0xFF }
                  sendEvent("onMidiMessage", mapOf(
                    "deviceId" to deviceId,
                    "portIndex" to portIndex,
                    "data" to bytes,
                    "timestamp" to timestamp
                  ))
                }
              }
              port.connect(receiver)
              outputs[portIndex] = port
            }
          }

          sessions[deviceId] = Session(device, inputs, outputs)
          promise.resolve(mapOf(
            "deviceId" to deviceId,
            "inputPortsOpened" to inputs.keys.toList(),
            "outputPortsOpened" to outputs.keys.toList()
          ))
        } catch (error: Exception) {
          try { device.close() } catch (_: Exception) {}
          promise.reject("E_MIDI_PORT_OPEN", error.message ?: "Could not open MIDI ports", error)
        }
      }, mainHandler)
    }

    Function("closeDevice") { deviceId: Int ->
      closeSession(deviceId)
      true
    }

    Function("sendMessage") { deviceId: Int, portIndex: Int, data: List<Int> ->
      require(data.isNotEmpty()) { "MIDI message must contain at least one byte" }
      require(data.all { it in 0..255 }) { "MIDI bytes must be in the range 0..255" }
      val session = sessions[deviceId] ?: error("USB MIDI device is not connected")
      val port = session.inputPorts[portIndex] ?: error("Device input port $portIndex is not open")
      val bytes = ByteArray(data.size) { index -> data[index].toByte() }
      try {
        port.send(bytes, 0, bytes.size)
        true
      } catch (error: IOException) {
        throw IllegalStateException("Could not send MIDI message", error)
      }
    }
  }

  private fun listUsbDevices(): List<MidiDeviceInfo> {
    val manager = midiManager ?: return emptyList()
    val devices = if (Build.VERSION.SDK_INT >= 33) {
      manager.getDevicesForTransport(MidiManager.TRANSPORT_MIDI_BYTE_STREAM)
    } else {
      manager.devices.toSet()
    }
    return devices.filter { it.type == MidiDeviceInfo.TYPE_USB }.sortedBy { it.id }
  }

  private fun describeDevice(info: MidiDeviceInfo): Map<String, Any?> {
    val properties = info.properties
    val inputPorts = info.ports
      .filter { it.type == MidiDeviceInfo.PortInfo.TYPE_INPUT }
      .map { port -> mapOf("portNumber" to port.portNumber, "name" to (port.name ?: "Device input ${port.portNumber}")) }
    val outputPorts = info.ports
      .filter { it.type == MidiDeviceInfo.PortInfo.TYPE_OUTPUT }
      .map { port -> mapOf("portNumber" to port.portNumber, "name" to (port.name ?: "Device output ${port.portNumber}")) }

    return mapOf(
      "id" to info.id,
      "name" to (properties.getString(MidiDeviceInfo.PROPERTY_NAME)
        ?: properties.getString(MidiDeviceInfo.PROPERTY_PRODUCT)
        ?: "USB MIDI device"),
      "manufacturer" to properties.getString(MidiDeviceInfo.PROPERTY_MANUFACTURER),
      "product" to properties.getString(MidiDeviceInfo.PROPERTY_PRODUCT),
      "inputPorts" to inputPorts,
      "outputPorts" to outputPorts
    )
  }

  private fun closeSession(deviceId: Int) {
    val session = sessions.remove(deviceId) ?: return
    session.inputPorts.values.forEach { port -> try { port.close() } catch (_: Exception) {} }
    session.outputPorts.values.forEach { port -> try { port.close() } catch (_: Exception) {} }
    try { session.device.close() } catch (_: Exception) {}
  }
}
