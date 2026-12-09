# Formato del log de eventos (`events.jsonl`)

Un objeto JSON por línea, en el orden en que ocurrieron. Lo escribe `JsonlEventSink`
(infraestructura) a partir de los eventos que emiten el dominio y la aplicación por el puerto `EventSink`.

## Campos comunes

| campo  | tipo            | significado |
|--------|-----------------|-------------|
| `seq`  | entero          | número de secuencia, creciente desde 1 |
| `type` | texto           | tipo de evento (tabla de abajo) |
| `node` | texto o `null`  | nodo que lo produce; `null` para eventos globales (wallets, génesis) |

Hashes, direcciones, claves y firmas van en hexadecimal en minúsculas.
Los montos y nonces son enteros. Los textos están en UTF-8.

## Tipos

| `type` | `node` | campos propios |
|---|---|---|
| `WalletCreated` | `null` | `name`, `address` (20 B), `publicKey` (33 B, comprimida) |
| `GenesisCreated` | `null` | `hash`, `txDigest` (hash de las asignaciones), `timestamp`, `allocations` (lista de `"dirección:monto"`), `difficultyBits`, `reward` |
| `NodeStarted` | nodo | `genesisHash` |
| `TransactionSubmitted` | nodo que la recibe | `txId`, `from`, `to`, `amount`, `nonce`, `signature` |
| `TransactionRejected` | nodo que la recibe | los mismos que `TransactionSubmitted` + `reason` |
| `MiningProgress` | nodo que mina | `index`, `nonce`, `hash`, `zeroBits` (bits iniciales en 0 de este hash), `target` (bits exigidos). Muestreado: uno cada N intentos y siempre el intento ganador |
| `BlockMined` | nodo que mina | `index`, `hash`, `prevHash`, `timestamp`, `miner`, `txDigest`, `nonce`, `txs` (lista de `txId`), `reward`, `attempts`, `millis`, `rewrite` (`true` si es el re-minado del ataque) |
| `BlockBroadcast` | nodo emisor | `index`, `hash`, `to` (lista de nodos) |
| `BlockAccepted` | nodo receptor | `index`, `hash`, `from` |
| `BlockRejected` | nodo receptor | `index`, `hash`, `from`, `reason` |
| `ChainTampered` | nodo deshonesto | `index`, `txIndex`, `field`, `oldValue`, `newValue`, `oldTxId`, `newTxId`, `storedHash`, `storedTxDigest`, `recomputedTxDigest` |
| `ChainValidated` | nodo que revisa | `valid`, `statuses` (uno por bloque, desde el #0: `"ok"` o el motivo del fallo) |

`txId` = SHA-256 de la transacción serializada completa (incluida la firma).

## Motivos (`reason` / `statuses`)

Transacciones: `firma inválida` · `nonce incorrecto: se esperaba X, llegó Y` · `saldo insuficiente: tiene X, intenta enviar Y`.

Bloques, en el orden en que se comprueban:
`txDigest no coincide con las transacciones` · `el hash guardado no coincide con el contenido` ·
`el hash no cumple la dificultad (N bits en cero)` · `firma inválida en la transacción i` ·
`índice X inesperado: …` · `prevHash no coincide con el último bloque local` · `transacción i: <motivo de transacción>`.

En `ChainValidated` además aparecen `prevHash no coincide con el hash del bloque anterior` y
`depende de un bloque inválido` (el bloque está bien por sí mismo, pero un antecesor no).

## Ejemplo

```json
{"seq":11,"type":"TransactionSubmitted","node":"nodo-A","txId":"3f…","from":"ea…","to":"f3…","amount":30,"nonce":0,"signature":"3044…"}
{"seq":147,"type":"BlockRejected","node":"nodo-A","index":1,"hash":"000002ea…","from":"nodo-C","reason":"firma inválida en la transacción 0"}
```

## Visor

El visor (`viewer/index.html`) se abre con doble clic. Como el navegador no deja leer archivos
locales con `fetch` desde `file://`, la demo escribe también `viewer/events.js`
(`window.MINICHAIN_EVENTS = [ … ]`) con los mismos objetos. Con un servidor estático el visor lee
`../events.jsonl` directamente, y siempre se puede arrastrar un `events.jsonl` a la página.
