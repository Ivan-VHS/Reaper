(() => {
  "use strict";
  const $ = (id) => document.getElementById(id);
  const input = $("linguistics-input"), output = $("linguistics-result"), status = $("linguistics-status"), runButton = $("linguistics-run");
  let catalog = null, lastResult = null;
  const json = (value) => JSON.stringify(value, null, 2);
  const say = (message, error = false) => { status.textContent = message; status.dataset.state = error ? "error" : "ready"; };
  async function request(path, payload) {
    const response = await fetch(path, {method:payload ? "POST" : "GET",headers:payload ? {"Content-Type":"application/json"} : {},body:payload ? JSON.stringify(payload) : undefined});
    let data={}; try{data=await response.json()}catch{}
    if(!response.ok) throw new Error(data.error || ("HTTP "+response.status));
    return data;
  }
  function renderTaskOptions() {
    const select=$("linguistics-operation"); select.replaceChildren();
    for(const [label,rows] of [["Локальные инструменты",catalog.operations||[]],["Модельные лингвистические задачи",catalog.tasks||[]]]) {
      const group=document.createElement("optgroup"); group.label=label;
      for(const row of rows){const option=document.createElement("option");option.value=row.id;option.textContent=row.label;group.append(option);}
      select.append(group);
    }
    updateOperationFields();
    $("linguistics-speech-note").textContent=(catalog.speech_io||{}).note||"Audio adapters are not connected.";
  }
  function updateOperationFields() {
    const id=$("linguistics-operation").value, local=["analyze","tokenize","normalize","transliterate","concordance","unicode"].includes(id);
    $("linguistics-ai-options").hidden=local;$("linguistics-local-options").hidden=!local;
    $("linguistics-normalize-options").hidden=id!=="normalize";$("linguistics-translit-options").hidden=id!=="transliterate";
    $("linguistics-concordance-options").hidden=id!=="concordance";$("linguistics-unicode-options").hidden=id!=="unicode";
    $("linguistics-source-label").textContent=local?"TEXT INPUT":"SOURCE TEXT";
    $("linguistics-run").textContent=local?"Выполнить локальную операцию":"Запустить анализ";
  }
  function payloadFromForm() {
    const operation=$("linguistics-operation").value, text=input.value;
    if(!text.trim()) throw new Error("Добавьте текст для обработки.");
    const payload={operation,text};
    if(operation==="normalize") payload.form=$("linguistics-normalization").value;
    if(operation==="transliterate"){payload.profile=$("linguistics-translit-profile").value;payload.direction=$("linguistics-translit-direction").value;}
    if(operation==="concordance"){payload.query=$("linguistics-query").value;payload.context_chars=Number($("linguistics-context-chars").value);payload.limit=100;}
    if(operation==="unicode") payload.limit=Number($("linguistics-unicode-limit").value);
    if(!["analyze","tokenize","normalize","transliterate","concordance","unicode"].includes(operation)){
      Object.assign(payload,{source_language:$("linguistics-source-language").value.trim()||"Auto-detect",target_language:$("linguistics-target-language").value.trim()||"English",
        locale:$("linguistics-locale").value.trim(),style:$("linguistics-style").value.trim()||"Faithful, clear, professional",
        domain:$("linguistics-domain").value.trim()||"General",context:$("linguistics-context").value.slice(0,5000),glossary:Array.from(document.querySelectorAll(".term-row")).map(row=>({source:row.querySelector(".term-source")?.value.trim()||"",target:row.querySelector(".term-target")?.value.trim()||"",mode:row.querySelector(".term-mode")?.value||"suggested"})).filter(term=>term.source&&term.target&&term.mode!=="suggested")});
    }
    return payload;
  }
  function renderResult(result) {
    lastResult=result;
    const value=typeof result.result==="string"?result.result:typeof result.text==="string"?result.text:null;
    $("linguistics-result-text").value=value||"";
    output.textContent=json(result);$("linguistics-result-text").hidden=!value;output.hidden=Boolean(value);
    $("linguistics-apply").disabled=!value;$("linguistics-copy").disabled=!(value||result);$("linguistics-export").disabled=!result;
    $("linguistics-metadata").textContent=(result.schema||"Kontexa result")+(result.review_required?" · требует проверки":" · локальный результат");
  }
  async function run(){
    runButton.disabled=true;say("Выполняется…");
    try{const result=await request("/api/linguistics",payloadFromForm());renderResult(result);say(result.review_required?"Результат готов. Проверьте вывод и предупреждения.":"Локальная операция завершена.");}
    catch(error){say(error.message,true)}finally{runButton.disabled=false}
  }
  $("linguistics-operation").addEventListener("change",updateOperationFields);runButton.addEventListener("click",run);
  $("linguistics-use-source").addEventListener("click",()=>{input.value=$("source-text").value;say("Исходный документ загружен в лабораторию.")});
  $("linguistics-use-target").addEventListener("click",()=>{input.value=$("target-text").value;say("Текущий перевод загружен в лабораторию.")});
  $("linguistics-copy").addEventListener("click",async()=>{if(!lastResult)return;const value=$("linguistics-result-text").hidden?json(lastResult):$("linguistics-result-text").value;try{await navigator.clipboard.writeText(value);say("Результат скопирован.")}catch{say("Буфер обмена недоступен.",true)}});
  $("linguistics-apply").addEventListener("click",()=>{const value=$("linguistics-result-text").value;if(!value||!confirm("Заменить текущее поле перевода результатом языковой операции?"))return;$("target-text").value=value;$("target-text").dispatchEvent(new Event("input",{bubbles:true}));say("Результат перенесён в поле перевода. Проверьте документ.")});
  $("linguistics-export").addEventListener("click",()=>{if(!lastResult)return;const blob=new Blob([json(lastResult)],{type:"application/json;charset=utf-8"});const url=URL.createObjectURL(blob);const link=document.createElement("a");link.href=url;link.download="kontexa-linguistics-result.json";link.click();URL.revokeObjectURL(url)});
  function renderLocale(){
    const locale=$("locale-code").value.trim()||navigator.language||"en-US", direction=$("locale-direction").value, writing=$("locale-writing").value;
    const amount=Number($("locale-amount").value),currency=$("locale-currency").value,dateValue=$("locale-date").value||new Date().toISOString().slice(0,10),zone=$("locale-timezone").value||"UTC",date=new Date(dateValue+"T12:00:00");
    try{
      const number=new Intl.NumberFormat(locale).format(amount),money=new Intl.NumberFormat(locale,{style:"currency",currency}).format(amount);
      const formattedDate=new Intl.DateTimeFormat(locale,{dateStyle:"full",timeZone:zone}).format(date);
      const formattedTime=new Intl.DateTimeFormat(locale,{dateStyle:"medium",timeStyle:"long",timeZone:zone}).format(date);
      const plurals=new Intl.PluralRules(locale),pluralForms=[0,1,2,5,21].map(n=>String(n)+": "+plurals.select(n)).join(" · ");
      const node=$("locale-preview");node.dir=direction;node.style.writingMode=writing;
      node.textContent=["Locale: "+Intl.getCanonicalLocales(locale)[0],"Number: "+number,"Currency ("+currency+"): "+money,"Date: "+formattedDate,
        "Date/time zone ("+zone+"): "+formattedTime,"Plural categories: "+pluralForms].join("\n");
      $("locale-status").textContent="Используются Intl-данные браузера; форматирование зависит от ICU/ОС.";
    }catch(error){$("locale-preview").textContent="";$("locale-status").textContent="Проверьте locale/currency/date/timezone: "+error.message}
  }
  $("locale-render").addEventListener("click",renderLocale);$("locale-code").value=navigator.language||"uk-UA";$("locale-date").value=new Date().toISOString().slice(0,10);
  request("/api/linguistics/catalog").then(data=>{catalog=data;renderTaskOptions();say("Языковая лаборатория готова.")}).catch(error=>say("Каталог операций недоступен: "+error.message,true));
  renderLocale();
})();