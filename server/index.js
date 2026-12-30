import express from "express";
import cors from "cors";
import rateLimit from "express-rate-limit";
import { initializeApp, cert } from "firebase-admin/app";
import { getAuth } from "firebase-admin/auth";
import { getFirestore, FieldValue } from "firebase-admin/firestore";
import { createHash, randomBytes, randomInt, createCipheriv, createDecipheriv } from "node:crypto";

const parseService = key => JSON.parse(process.env[key]);
let chatlyAuth=null, db=null, encKey=Buffer.alloc(0);
let configError="";
try {
  if(!process.env.CHATLY_SERVICE_ACCOUNT_JSON||!process.env.MINECRAFT_SERVICE_ACCOUNT_JSON||!process.env.CODE_ENCRYPTION_KEY) throw new Error("Firebase service accounts and CODE_ENCRYPTION_KEY are not configured.");
  const chatlyApp=initializeApp({credential:cert(parseService("CHATLY_SERVICE_ACCOUNT_JSON"))},"chatly-auth");
  const gameApp=initializeApp({credential:cert(parseService("MINECRAFT_SERVICE_ACCOUNT_JSON"))},"minecraft-data");
  chatlyAuth=getAuth(chatlyApp);
  db=getFirestore(gameApp);
  const encryptionSecret=process.env.CODE_ENCRYPTION_KEY;
  if(encryptionSecret.length<32) throw new Error("CODE_ENCRYPTION_KEY must contain at least 32 characters.");
  encKey=createHash("sha256").update(encryptionSecret,"utf8").digest();
} catch(e) { configError=e.message; console.error("API setup incomplete:",configError); }
const app=express();
const allowedOrigins=new Set(["https://dimonix-developer.github.io","http://localhost:5500","http://127.0.0.1:5500"]);
app.use(cors({origin(origin,cb){if(!origin||allowedOrigins.has(origin))return cb(null,true);cb(new Error("Origin not allowed"));},methods:["GET","POST"],allowedHeaders:["Authorization","Content-Type"]}));
app.use(express.json({limit:"20kb"}));
app.use("/api",rateLimit({windowMs:60_000,limit:30,standardHeaders:true,legacyHeaders:false}));
const hashCode=code=>createHash("sha256").update(code).digest("hex");
function newCode(length){let out=String(randomInt(1,10));while(out.length<length)out+=String(randomInt(0,10));return out;}
function encryptCode(code){const iv=randomBytes(12);const cipher=createCipheriv("aes-256-gcm",encKey,iv);const data=Buffer.concat([cipher.update(code,"utf8"),cipher.final()]);return {iv:iv.toString("hex"),tag:cipher.getAuthTag().toString("hex"),data:data.toString("hex")};}
function decryptCode(v){const decipher=createDecipheriv("aes-256-gcm",encKey,Buffer.from(v.iv,"hex"));decipher.setAuthTag(Buffer.from(v.tag,"hex"));return Buffer.concat([decipher.update(Buffer.from(v.data,"hex")),decipher.final()]).toString("utf8");}
async function auth(req,res,next){try{if(!chatlyAuth||!db||encKey.length!==32)return res.status(503).json({error:"Сервер ещё не подключён к Firebase. Администратор должен завершить настройку."});const header=req.headers.authorization||"";if(!header.startsWith("Bearer "))return res.status(401).json({error:"Нужен вход через Chatly ID."});req.user=await chatlyAuth.verifyIdToken(header.slice(7),true);if(!req.user.email)return res.status(403).json({error:"У аккаунта Chatly ID не указан Email."});next();}catch(e){return res.status(401).json({error:"Сессия Chatly ID недействительна. Войди заново."});}}
const validGame=g=>g==="java"||g==="bedrock";
async function sendReceipt(email,game,code,orderId){if(!process.env.RESEND_API_KEY||!process.env.MAIL_FROM)return false;const subject="Ваш заказ Dimonix Store готов";const html=`<div style="font-family:Arial,sans-serif;max-width:560px;margin:auto;padding:24px;color:#18251c"><h1>Dimonix Store</h1><h2>Демонстрационный заказ оформлен</h2><p>Игра: <b>${game==="java"?"Minecraft Java by Dimonix":"Minecraft Bedrock by Dimonix"}</b></p><p>Номер заказа: ${orderId}</p><p>Ваш код активации:</p><div style="font-size:24px;font-weight:bold;letter-spacing:2px;background:#eef7ef;padding:16px;border-radius:12px">${code}</div><p>Код можно активировать на сайте Dimonix Store. Он одноразовый.</p><hr><p><b>Важно:</b> это демонстрационный заказ. Денежные средства не списывались. Это не подтверждение реальной оплаты и не фискальный чек.</p></div>`;
const response=await fetch("https://api.resend.com/emails",{method:"POST",headers:{"Authorization":"Bearer "+process.env.RESEND_API_KEY,"Content-Type":"application/json"},body:JSON.stringify({from:process.env.MAIL_FROM,to:[email],subject,html})});if(!response.ok)throw new Error("Mail provider error "+response.status);return true;}
app.get("/api/health",(req,res)=>res.json({ok:true,service:"dimonix-server-minecraft",mode:"demo-no-payments",configured:!!(chatlyAuth&&db&&encKey.length===32),setupMessage:configError||undefined}));
app.get("/api/me",auth,async(req,res)=>{try{const uid=req.user.uid;const [licenseSnap,ordersSnap]=await Promise.all([db.collection("users").doc(uid).collection("licenses").get(),db.collection("orders").where("uid","==",uid).limit(50).get()]);const licenses=licenseSnap.docs.filter(d=>d.data().status!=="inactive").map(d=>({game:d.id,activatedAt:d.data().activatedAt?.toDate?.().toISOString()||null}));const deactivatedLicenses=licenseSnap.docs.filter(d=>d.data().status==="inactive").map(d=>({product:d.id,deactivatedAt:d.data().deactivatedAt?.toDate?.().toISOString()||null}));const orders=ordersSnap.docs.map(d=>{const x=d.data();return {orderId:d.id,game:x.game,createdAt:x.createdAt?.toDate?.().toISOString()||null,code:decryptCode(x.encryptedCode),used:!!x.usedAt,emailSent:!!x.emailSent};}).sort((a,b)=>(b.createdAt||"").localeCompare(a.createdAt||""));res.json({licenses,deactivatedLicenses,orders});}catch(e){console.error(e);res.status(500).json({error:"Не удалось загрузить личный кабинет."});}});
app.get("/api/license/:game",auth,async(req,res)=>{const game=req.params.game;if(!validGame(game))return res.status(400).json({error:"Неизвестная игра."});try{const snap=await db.collection("users").doc(req.user.uid).collection("licenses").doc(game).get();res.json({game,active:snap.exists&&snap.data().status!=="inactive"});}catch(e){console.error(e);res.status(500).json({error:"Не удалось проверить лицензию."});}});
app.post("/api/license/:game/deactivate",auth,async(req,res)=>{const game=req.params.game;if(!validGame(game))return res.status(400).json({error:"Неизвестная игра."});try{const ref=db.collection("users").doc(req.user.uid).collection("licenses").doc(game);await db.runTransaction(async tx=>{const snap=await tx.get(ref);if(!snap.exists)throw new Error("NO_LICENSE");if(snap.data().status==="inactive")throw new Error("ALREADY_INACTIVE");tx.update(ref,{status:"inactive",deactivatedAt:FieldValue.serverTimestamp()});});res.json({ok:true,game,active:false});}catch(e){if(e.message==="NO_LICENSE"||e.message==="ALREADY_INACTIVE")return res.status(409).json({error:e.message==="NO_LICENSE"?"Активная лицензия не найдена.":"Эта игра уже деактивирована."});console.error(e);res.status(500).json({error:"Не удалось деактивировать игру."});}});
app.post("/api/license/:game/reactivate",auth,async(req,res)=>{const game=req.params.game;if(!validGame(game))return res.status(400).json({error:"Неизвестная игра."});try{const ref=db.collection("users").doc(req.user.uid).collection("licenses").doc(game);await db.runTransaction(async tx=>{const snap=await tx.get(ref);if(!snap.exists)throw new Error("NO_LICENSE");if(snap.data().status!=="inactive")throw new Error("ALREADY_ACTIVE");tx.update(ref,{status:"active",reactivatedAt:FieldValue.serverTimestamp(),deactivatedAt:FieldValue.delete()});});res.json({ok:true,game,active:true});}catch(e){if(e.message==="NO_LICENSE"||e.message==="ALREADY_ACTIVE")return res.status(409).json({error:e.message==="NO_LICENSE"?"Лицензия не найдена.":"Эта игра уже активирована."});console.error(e);res.status(500).json({error:"Не удалось восстановить лицензию."});}});
app.post("/api/purchase",auth,async(req,res)=>{const game=req.body?.game;if(!validGame(game))return res.status(400).json({error:"Неизвестная игра."});try{const uid=req.user.uid;const license=await db.collection("users").doc(uid).collection("licenses").doc(game).get();if(license.exists)return res.status(409).json({error:"Эта игра уже активирована в твоём аккаунте."});let code,codeHash,codeRef;for(let i=0;i<8;i++){code=newCode(randomInt(0,2)?15:25);codeHash=hashCode(code);codeRef=db.collection("activationCodes").doc(codeHash);const exists=await codeRef.get();if(!exists.exists)break;code=null;}if(!code)return res.status(503).json({error:"Не удалось создать уникальный код. Попробуй ещё раз."});const orderRef=db.collection("orders").doc();await db.runTransaction(async tx=>{const freshLicense=await tx.get(db.collection("users").doc(uid).collection("licenses").doc(game));const freshCode=await tx.get(codeRef);if(freshLicense.exists)throw new Error("ALREADY_ACTIVE");if(freshCode.exists)throw new Error("CODE_COLLISION");tx.create(codeRef,{game,status:"unused",createdAt:FieldValue.serverTimestamp(),orderId:orderRef.id,uid});tx.create(orderRef,{uid,game,codeHash,encryptedCode:encryptCode(code),createdAt:FieldValue.serverTimestamp(),usedAt:null,kind:"demo"});});let emailSent=false;try{emailSent=await sendReceipt(req.user.email,game,code,orderRef.id);}catch(e){console.error("Email send failed:",e.message);}await orderRef.set({emailSent,emailSentAt:emailSent?FieldValue.serverTimestamp():null,emailStatus:emailSent?"sent":(!process.env.RESEND_API_KEY||!process.env.MAIL_FROM?"not_configured":"failed")},{merge:true});res.json({ok:true,game,orderId:orderRef.id,code,email:req.user.email,emailSent,emailStatus:emailSent?"sent":(!process.env.RESEND_API_KEY||!process.env.MAIL_FROM?"not_configured":"failed"),mode:"demo"});}catch(e){if(e.message==="ALREADY_ACTIVE")return res.status(409).json({error:"Эта игра уже активирована в твоём аккаунте."});console.error(e);res.status(500).json({error:"Не удалось оформить демонстрационный заказ."});}});
app.post("/api/orders/:orderId/resend-email",auth,async(req,res)=>{try{const ref=db.collection("orders").doc(req.params.orderId);const snap=await ref.get();if(!snap.exists||snap.data().uid!==req.user.uid)return res.status(404).json({error:"Заказ не найден."});const order=snap.data();const code=decryptCode(order.encryptedCode);const sent=await sendReceipt(req.user.email,order.game,code,ref.id);if(!sent)return res.status(503).json({error:"Почта ещё не настроена на сервере. Заказ и код сохранены."});await ref.set({emailSent:true,emailSentAt:FieldValue.serverTimestamp(),emailStatus:"sent"},{merge:true});res.json({ok:true,emailSent:true,email:req.user.email});}catch(e){console.error("Resend email failed:",e.message);res.status(502).json({error:"Не удалось отправить письмо. Попробуй позже."});}});
app.post("/api/activate",auth,async(req,res)=>{const {code,game}=req.body||{};if(!validGame(game)||typeof code!=="string"||!(/^[0-9]{15}$/.test(code)||/^[0-9]{25}$/.test(code)))return res.status(400).json({error:"Проверь игру и код из 15 или 25 цифр."});const codeHash=hashCode(code),codeRef=db.collection("activationCodes").doc(codeHash),licenseRef=db.collection("users").doc(req.user.uid).collection("licenses").doc(game);try{await db.runTransaction(async tx=>{const [codeSnap,licenseSnap]=await Promise.all([tx.get(codeRef),tx.get(licenseRef)]);if(licenseSnap.exists)throw new Error("ALREADY_ACTIVE");if(!codeSnap.exists)throw new Error("NOT_FOUND");const data=codeSnap.data();if(data.game!==game)throw new Error("WRONG_GAME");if(data.uid&&data.uid!==req.user.uid)throw new Error("WRONG_OWNER");if(data.status!=="unused")throw new Error("USED");tx.update(codeRef,{status:"used",usedBy:req.user.uid,usedAt:FieldValue.serverTimestamp()});tx.set(licenseRef,{game,activatedAt:FieldValue.serverTimestamp(),codeHash});if(data.orderId){tx.update(db.collection("orders").doc(data.orderId),{usedAt:FieldValue.serverTimestamp()});}});res.json({ok:true,game,activated:true});}catch(e){const errors={ALREADY_ACTIVE:"Эта игра уже активирована в твоём аккаунте.",NOT_FOUND:"Такого кода нет.",WRONG_GAME:"Этот код предназначен для другой игры.",WRONG_OWNER:"Этот код привязан к другому Chatly ID.",USED:"Этот код уже использован."};if(errors[e.message])return res.status(409).json({error:errors[e.message]});console.error(e);res.status(500).json({error:"Не удалось активировать код."});}});

function digest(value){return createHash("sha256").update(value).digest("hex");}
app.post("/api/device/start",async(req,res)=>{
  if(!db||encKey.length!==32)return res.status(503).json({error:"Сервер ещё не подключён к Firebase."});
  try{
    const sessionId=randomBytes(16).toString("hex");
    const deviceSecret=randomBytes(32).toString("hex");
    const userCode=randomBytes(8).toString("hex").toUpperCase();
    const expiresAt=Date.now()+5*60*1000;
    await db.collection("deviceSessions").doc(sessionId).create({
      secretHash:digest(deviceSecret),userCodeHash:digest(userCode),status:"pending",
      expiresAt,createdAt:FieldValue.serverTimestamp()
    });
    const verificationUrl="https://dimonix-developer.github.io/Minecraft-Bedrock-by-Dimonix/?deviceSession="+encodeURIComponent(sessionId)+"&userCode="+encodeURIComponent(userCode);
    res.json({ok:true,sessionId,deviceSecret,userCode,verificationUrl,expiresIn:300});
  }catch(e){console.error("Device start failed:",e);res.status(500).json({error:"Не удалось начать вход на устройстве."});}
});
app.post("/api/device/approve",auth,async(req,res)=>{
  const {sessionId,userCode}=req.body||{};
  if(typeof sessionId!=="string"||typeof userCode!=="string")return res.status(400).json({error:"Не хватает данных подтверждения."});
  try{
    const ref=db.collection("deviceSessions").doc(sessionId);
    await db.runTransaction(async tx=>{
      const snap=await tx.get(ref);
      if(!snap.exists)throw new Error("NOT_FOUND");
      const data=snap.data();
      if(data.status!=="pending")throw new Error("NOT_PENDING");
      if(data.expiresAt<Date.now())throw new Error("EXPIRED");
      if(data.userCodeHash!==digest(userCode.trim().toUpperCase()))throw new Error("BAD_CODE");
      tx.update(ref,{status:"approved",uid:req.user.uid,email:req.user.email,encryptedToken:encryptCode(req.headers.authorization.slice(7)),approvedAt:FieldValue.serverTimestamp()});
    });
    res.json({ok:true,approved:true});
  }catch(e){
    const messages={NOT_FOUND:"Запрос входа не найден.",NOT_PENDING:"Этот запрос уже подтверждён или закрыт.",EXPIRED:"Код входа истёк. Запусти вход в игре заново.",BAD_CODE:"Код не совпадает. Проверь его на экране игры."};
    res.status(400).json({error:messages[e.message]||"Не удалось подтвердить вход."});
  }
});
app.post("/api/device/poll",async(req,res)=>{
  const {sessionId,deviceSecret}=req.body||{};
  if(typeof sessionId!=="string"||typeof deviceSecret!=="string")return res.status(400).json({error:"Неверные данные устройства."});
  try{
    const ref=db.collection("deviceSessions").doc(sessionId);
    let response={status:"pending"};
    await db.runTransaction(async tx=>{
      const snap=await tx.get(ref);
      if(!snap.exists)throw new Error("NOT_FOUND");
      const data=snap.data();
      if(data.secretHash!==digest(deviceSecret))throw new Error("BAD_SECRET");
      if(data.expiresAt<Date.now()){tx.delete(ref);throw new Error("EXPIRED");}
      if(data.status==="approved"){
        response={status:"approved",idToken:decryptCode(data.encryptedToken),email:data.email||""};
        tx.update(ref,{status:"consumed",encryptedToken:FieldValue.delete(),consumedAt:FieldValue.serverTimestamp()});
      }else if(data.status==="consumed")throw new Error("CONSUMED");
    });
    res.json(response);
  }catch(e){
    const messages={NOT_FOUND:"Сеанс входа не найден.",BAD_SECRET:"Проверка устройства не пройдена.",EXPIRED:"Время входа истекло. Запусти его заново.",CONSUMED:"Этот сеанс уже использован."};
    res.status(400).json({error:messages[e.message]||"Не удалось проверить вход."});
  }
});
const port=process.env.PORT||3000;
app.listen(port,"0.0.0.0",()=>console.log("Dimonix activation API listening on "+port));
